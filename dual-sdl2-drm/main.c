/*
 * FriendlyARM Mini210s — Dual-Display SDL2 + DRM/KMS Example (Zero-Tearing)
 * =========================================================================
 *
 * Overview
 * --------
 * On a standard Linux desktop, a display server (Xorg or a Wayland compositor)
 * owns /dev/dri/card0 ("DRM Master") and manages multiple monitors. On an
 * embedded board without X11/Wayland, an application can act as DRM Master
 * itself and drive both S5PV210 display pipelines simultaneously at their
 * native resolutions — with no 3D GPU, no Mesa, and no EGL/GBM:
 *
 *   1. LCD  (DPI-1,    800x480)   : 4-channel telemetry bargraph control deck
 *   2. HDMI (HDMI-A-1, 1920x1080) : Full HD dual-trace live oscilloscope
 *
 * Rendering & Synchronization Architecture
 * ----------------------------------------
 *   - Each output allocates TWO DRM "dumb buffers" (front + back) mapped into
 *     userspace via mmap().
 *   - Each dumb buffer is wrapped directly in an SDL_Surface (zero-copy) and
 *     an SDL_Renderer created with SDL_CreateSoftwareRenderer(), so standard
 *     SDL2 2D drawing calls render straight into the back buffer.
 *   - Once a frame is complete, drmModePageFlip() schedules an atomic swap at
 *     the next vertical blanking interval (VBlank), and poll()+drmHandleEvent()
 *     waits until both CRTC flips have completed. This completely eliminates
 *     flicker, horizontal tearing, and refresh-rate beat artifacts.
 *   - Real-time FPS (measured with CLOCK_MONOTONIC) and total CPU usage
 *     (computed from /proc/stat jiffies) are rendered on both screens using a
 *     self-contained 5x7 bitmap font (no SDL_ttf dependency required).
 *
 * Build & Run
 * -----------
 *   make
 *   sudo ./mini210s-dual-sdl2          # run until Ctrl+C
 *   sudo ./mini210s-dual-sdl2 45       # run for 45 seconds
 */

#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

#include <xf86drm.h>
#include <xf86drmMode.h>
#include <SDL2/SDL.h>

/* Set to 0 by SIGINT / SIGTERM handler so we cleanly restore both CRTCs. */
static volatile sig_atomic_t running = 1;
static void on_sig(int sig) {
    (void)sig;
    running = 0;
}

/* Return monotonic time in seconds for accurate FPS and animation timing. */
static double now_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

/* ============================================================================
 * Real-Time System CPU Usage Reader (/proc/stat)
 * ============================================================================
 * Reads the aggregate "cpu" line from /proc/stat and computes the percentage
 * of non-idle time elapsed since the previous sample.
 */
struct cpu_meter {
    uint64_t prev_total;
    uint64_t prev_idle;
    double   last_sample_t;
    double   usage_pct;
};

static void cpu_meter_sample(struct cpu_meter *m, double now) {
    /* Refresh at ~2 Hz to keep /proc parsing negligible and readout steady. */
    if (m->last_sample_t > 0.0 && (now - m->last_sample_t) < 0.5)
        return;

    FILE *fp = fopen("/proc/stat", "r");
    if (!fp) return;

    unsigned long long user = 0, nice = 0, sys = 0, idle = 0;
    unsigned long long iowait = 0, irq = 0, softirq = 0, steal = 0;
    int n = fscanf(fp, "cpu %llu %llu %llu %llu %llu %llu %llu %llu",
                   &user, &nice, &sys, &idle, &iowait, &irq, &softirq, &steal);
    fclose(fp);
    if (n < 4) return;

    uint64_t cur_idle  = idle + iowait;
    uint64_t cur_total = user + nice + sys + idle + iowait + irq + softirq + steal;

    if (m->prev_total > 0 && cur_total > m->prev_total) {
        uint64_t dt = cur_total - m->prev_total;
        uint64_t di = cur_idle  - m->prev_idle;
        m->usage_pct = 100.0 * (double)(dt - di) / (double)dt;
        if (m->usage_pct < 0.0)   m->usage_pct = 0.0;
        if (m->usage_pct > 100.0) m->usage_pct = 100.0;
    }

    m->prev_total    = cur_total;
    m->prev_idle     = cur_idle;
    m->last_sample_t = now;
}

/* ============================================================================
 * Minimal Self-Contained 5x7 Bitmap Font (ASCII Subset)
 * ============================================================================
 * Each glyph is encoded as 7 rows of 5 bits (MSB = leftmost pixel). This lets
 * us display crisp, scalable HUD text (FPS, CPU %, screen titles) on both
 * 800x480 and 1920x1080 without requiring SDL_ttf or external font files.
 */
struct glyph5x7 {
    char ch;
    uint8_t rows[7];
};

static const struct glyph5x7 FONT_5X7[] = {
    { ' ', {0x00,0x00,0x00,0x00,0x00,0x00,0x00} },
    { '.', {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C} },
    { ':', {0x00,0x0C,0x0C,0x00,0x0C,0x0C,0x00} },
    { '-', {0x00,0x00,0x00,0x1F,0x00,0x00,0x00} },
    { '/', {0x01,0x02,0x02,0x04,0x08,0x08,0x10} },
    { '%', {0x19,0x19,0x02,0x04,0x08,0x13,0x13} },
    { '(', {0x02,0x04,0x08,0x08,0x08,0x04,0x02} },
    { ')', {0x08,0x04,0x02,0x02,0x02,0x04,0x08} },
    { '|', {0x04,0x04,0x04,0x04,0x04,0x04,0x04} },
    { '0', {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E} },
    { '1', {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E} },
    { '2', {0x0E,0x11,0x01,0x02,0x04,0x08,0x1F} },
    { '3', {0x1F,0x02,0x04,0x02,0x01,0x11,0x0E} },
    { '4', {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02} },
    { '5', {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E} },
    { '6', {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E} },
    { '7', {0x1F,0x01,0x02,0x04,0x08,0x08,0x08} },
    { '8', {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E} },
    { '9', {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C} },
    { 'A', {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11} },
    { 'B', {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E} },
    { 'C', {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E} },
    { 'D', {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C} },
    { 'E', {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F} },
    { 'F', {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10} },
    { 'G', {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F} },
    { 'H', {0x11,0x11,0x11,0x1F,0x11,0x11,0x11} },
    { 'I', {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E} },
    { 'K', {0x11,0x12,0x14,0x18,0x14,0x12,0x11} },
    { 'L', {0x10,0x10,0x10,0x10,0x10,0x10,0x1F} },
    { 'M', {0x11,0x1B,0x15,0x15,0x11,0x11,0x11} },
    { 'N', {0x11,0x19,0x15,0x13,0x11,0x11,0x11} },
    { 'O', {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E} },
    { 'P', {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10} },
    { 'R', {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11} },
    { 'S', {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E} },
    { 'T', {0x1F,0x04,0x04,0x04,0x04,0x04,0x04} },
    { 'U', {0x11,0x11,0x11,0x11,0x11,0x11,0x0E} },
    { 'V', {0x11,0x11,0x11,0x11,0x11,0x0A,0x04} },
    { 'W', {0x11,0x11,0x11,0x15,0x15,0x1B,0x11} },
    { 'X', {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11} },
    { 'Y', {0x11,0x11,0x0A,0x04,0x04,0x04,0x04} },
    { 'Z', {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F} },
};

static const uint8_t *find_glyph(char ch) {
    char up = (char)toupper((unsigned char)ch);
    for (size_t i = 0; i < sizeof(FONT_5X7) / sizeof(FONT_5X7[0]); i++) {
        if (FONT_5X7[i].ch == up)
            return FONT_5X7[i].rows;
    }
    return FONT_5X7[0].rows; /* Space fallback */
}

/* Draw an ASCII string using filled SDL_Rect blocks at integer pixel scale. */
static void draw_text(SDL_Renderer *ren, int x, int y, int scale,
                      uint8_t r, uint8_t g, uint8_t b, const char *text) {
    SDL_SetRenderDrawColor(ren, r, g, b, 255);
    int cx = x;
    for (const char *p = text; *p; p++) {
        const uint8_t *rows = find_glyph(*p);
        for (int row = 0; row < 7; row++) {
            uint8_t bits = rows[row];
            for (int col = 0; col < 5; col++) {
                if (bits & (0x10u >> col)) {
                    SDL_Rect px = { cx + col * scale, y + row * scale, scale, scale };
                    SDL_RenderFillRect(ren, &px);
                }
            }
        }
        cx += 6 * scale; /* 5px glyph + 1px spacing */
    }
}

/* ============================================================================
 * DRM/KMS Double-Buffered Output Abstraction
 * ============================================================================
 */
struct drm_buf {
    uint32_t      handle;   /* GEM handle returned by DRM_IOCTL_MODE_CREATE_DUMB */
    uint32_t      fb_id;    /* Kernel framebuffer ID registered via drmModeAddFB */
    uint32_t      pitch;    /* Row stride in bytes                               */
    uint32_t      size;     /* Total buffer size in bytes                        */
    uint8_t      *map;      /* Userspace mmap() pointer to pixel memory (XRGB8888) */
    SDL_Surface  *surf;     /* Zero-copy SDL_Surface wrapping `map`              */
    SDL_Renderer *ren;      /* Software SDL_Renderer targeting `surf`            */
};

struct drm_out {
    uint32_t        conn_id;      /* DRM connector ID (DPI-1 or HDMI-A-1)        */
    uint32_t        crtc_id;      /* DRM CRTC ID (FIMD for LCD, Mixer for HDMI)  */
    drmModeModeInfo mode;         /* Active video timing (800x480 or 1920x1080)  */
    drmModeCrtc    *saved_crtc;   /* Original CRTC state restored on exit        */
    uint32_t        w, h;         /* Active width & height in pixels             */
    struct drm_buf  bufs[2];      /* Double buffers: bufs[front] is on screen    */
    int             front;        /* Index (0 or 1) currently scanned out        */
    int             flip_pending; /* 1 while waiting for VBlank page-flip event  */
};

/* Allocate one XRGB8888 dumb buffer and bind an SDL2 software renderer to it. */
static int alloc_buf(int fd, uint32_t w, uint32_t h, struct drm_buf *b) {
    memset(b, 0, sizeof(*b));

    struct drm_mode_create_dumb creq = { .width = w, .height = h, .bpp = 32 };
    if (drmIoctl(fd, DRM_IOCTL_MODE_CREATE_DUMB, &creq) < 0) return -1;
    b->handle = creq.handle;
    b->pitch  = creq.pitch;
    b->size   = creq.size;

    if (drmModeAddFB(fd, w, h, 24, 32, b->pitch, b->handle, &b->fb_id) < 0)
        return -2;

    struct drm_mode_map_dumb mreq = { .handle = b->handle };
    if (drmIoctl(fd, DRM_IOCTL_MODE_MAP_DUMB, &mreq) < 0) return -3;

    b->map = mmap(0, b->size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, mreq.offset);
    if (b->map == MAP_FAILED) {
        b->map = NULL;
        return -4;
    }
    memset(b->map, 0, b->size);

    /* Wrap the DRM dumb buffer directly in an SDL_Surface (little-endian XRGB8888). */
    b->surf = SDL_CreateRGBSurfaceFrom(b->map, (int)w, (int)h, 32, (int)b->pitch,
                                       0x00FF0000, 0x0000FF00, 0x000000FF, 0);
    if (!b->surf) return -5;

    b->ren = SDL_CreateSoftwareRenderer(b->surf);
    if (!b->ren) return -6;

    return 0;
}

static void free_buf(int fd, struct drm_buf *b) {
    if (b->ren)   SDL_DestroyRenderer(b->ren);
    if (b->surf)  SDL_FreeSurface(b->surf);
    if (b->map)   munmap(b->map, b->size);
    if (b->fb_id) drmModeRmFB(fd, b->fb_id);
    if (b->handle) {
        struct drm_mode_destroy_dumb dreq = { .handle = b->handle };
        drmIoctl(fd, DRM_IOCTL_MODE_DESTROY_DUMB, &dreq);
    }
}

/*
 * Locate a connected DRM connector of `conn_type` (e.g. DPI or HDMI-A), pick
 * the requested resolution (`pref_w` x `pref_h`), bind an unused CRTC, and
 * allocate two dumb buffers for tear-free double buffering.
 */
static int setup_out(int fd, drmModeRes *res, uint32_t conn_type,
                     uint32_t pref_w, uint32_t pref_h, uint32_t used_crtc,
                     struct drm_out *o) {
    memset(o, 0, sizeof(*o));

    drmModeConnector *c = NULL;
    for (int i = 0; i < res->count_connectors; i++) {
        drmModeConnector *cand = drmModeGetConnector(fd, res->connectors[i]);
        if (!cand) continue;
        if (cand->connection == DRM_MODE_CONNECTED &&
            cand->connector_type == conn_type && cand->count_modes > 0) {
            c = cand;
            break;
        }
        drmModeFreeConnector(cand);
    }
    if (!c) return -1;
    o->conn_id = c->connector_id;

    /* Select exact requested resolution, or fall back to preferred/first mode. */
    o->mode = c->modes[0];
    for (int i = 0; i < c->count_modes; i++) {
        if (pref_w && c->modes[i].hdisplay == pref_w && c->modes[i].vdisplay == pref_h) {
            o->mode = c->modes[i];
            break;
        }
        if (!pref_w && (c->modes[i].type & DRM_MODE_TYPE_PREFERRED)) {
            o->mode = c->modes[i];
            break;
        }
    }

    /* Find an encoder and a CRTC not already claimed by the other display. */
    for (int i = 0; i < c->count_encoders && !o->crtc_id; i++) {
        drmModeEncoder *enc = drmModeGetEncoder(fd, c->encoders[i]);
        if (!enc) continue;
        for (int j = 0; j < res->count_crtcs; j++) {
            if ((enc->possible_crtcs & (1u << j)) && res->crtcs[j] != used_crtc) {
                o->crtc_id = res->crtcs[j];
                break;
            }
        }
        drmModeFreeEncoder(enc);
    }
    drmModeFreeConnector(c);
    if (!o->crtc_id) return -2;

    o->w = o->mode.hdisplay;
    o->h = o->mode.vdisplay;

    if (alloc_buf(fd, o->w, o->h, &o->bufs[0]) < 0 ||
        alloc_buf(fd, o->w, o->h, &o->bufs[1]) < 0)
        return -3;

    /* Save current CRTC (fbcon) so we can restore the console cleanly on exit. */
    o->saved_crtc = drmModeGetCrtc(fd, o->crtc_id);
    o->front = 0;

    if (drmModeSetCrtc(fd, o->crtc_id, o->bufs[0].fb_id, 0, 0,
                       &o->conn_id, 1, &o->mode) < 0)
        return -4;

    return 0;
}

static void cleanup_out(int fd, struct drm_out *o) {
    if (!o->crtc_id) return;
    if (o->saved_crtc) {
        drmModeSetCrtc(fd, o->saved_crtc->crtc_id, o->saved_crtc->buffer_id,
                       o->saved_crtc->x, o->saved_crtc->y, &o->conn_id, 1,
                       &o->saved_crtc->mode);
        drmModeFreeCrtc(o->saved_crtc);
    }
    free_buf(fd, &o->bufs[0]);
    free_buf(fd, &o->bufs[1]);
}

/* Callback invoked by drmHandleEvent() once a scheduled page-flip completes. */
static void page_flip_handler(int fd, unsigned int frame, unsigned int sec,
                              unsigned int usec, void *data) {
    (void)fd; (void)frame; (void)sec; (void)usec;
    struct drm_out *o = (struct drm_out *)data;
    if (o) o->flip_pending = 0;
}

/* Queue an atomic VBlank-synchronized swap to `back` buffer. */
static void present_out(int fd, struct drm_out *o, int back) {
    if (drmModePageFlip(fd, o->crtc_id, o->bufs[back].fb_id,
                        DRM_MODE_PAGE_FLIP_EVENT, o) == 0) {
        o->flip_pending = 1;
        o->front = back;
    } else {
        /* Fallback if a driver does not support async page-flip. */
        drmModeSetCrtc(fd, o->crtc_id, o->bufs[back].fb_id, 0, 0,
                       &o->conn_id, 1, &o->mode);
        o->front = back;
    }
}

/* Block until all pending VBlank page flips on both displays have finished. */
static void wait_flips(int fd, struct drm_out *a, struct drm_out *b) {
    drmEventContext ev = {
        .version = DRM_EVENT_CONTEXT_VERSION,
        .page_flip_handler = page_flip_handler,
    };
    struct pollfd pfd = { .fd = fd, .events = POLLIN };
    while ((a->flip_pending || b->flip_pending) && running) {
        int r = poll(&pfd, 1, 100);
        if (r > 0 && (pfd.revents & POLLIN))
            drmHandleEvent(fd, &ev);
        else if (r == 0)
            break; /* Timeout safeguard */
    }
}

/* ============================================================================
 * Screen 1: LCD S700 (800x480) — Compact Control Deck & Live Telemetry
 * ============================================================================
 */
static void draw_lcd(struct drm_out *o, int idx, double t, double fps, double cpu_pct) {
    SDL_Renderer *r = o->bufs[idx].ren;

    /* Dark navy background */
    SDL_SetRenderDrawColor(r, 12, 22, 42, 255);
    SDL_RenderClear(r);

    /* Top header bar with screen identity + live FPS & CPU % HUD */
    SDL_Rect hdr = { 0, 0, (int)o->w, 56 };
    SDL_SetRenderDrawColor(r, 0, 110, 175, 255);
    SDL_RenderFillRect(r, &hdr);

    draw_text(r, 16, 20, 2, 255, 255, 255, "LCD S700 800X480");

    char hud[64];
    snprintf(hud, sizeof(hud), "FPS:%4.1f | CPU:%3.0f%%", fps, cpu_pct);
    draw_text(r, 470, 20, 2, 255, 240, 120, hud);

    /* 4 animated channel bargraphs (CH1..CH3 synthetic, CH4 = live CPU load) */
    const uint8_t col[4][3] = {
        {  0, 220, 255},
        { 80, 240, 120},
        {255, 190,  40},
        {255,  90, 110}
    };
    const char *labels[4] = { "CH1", "CH2", "CH3", "CPU" };

    for (int i = 0; i < 4; i++) {
        int x = 50 + i * 180;
        SDL_Rect bg = { x, 92, 120, 310 };
        SDL_SetRenderDrawColor(r, 28, 42, 70, 255);
        SDL_RenderFillRect(r, &bg);
        SDL_SetRenderDrawColor(r, 90, 130, 180, 255);
        SDL_RenderDrawRect(r, &bg);

        double v = (i == 3)
            ? (cpu_pct / 100.0)
            : (0.5 + 0.45 * sin(t * (1.2 + 0.4 * i) + i * 1.1));
        if (v < 0.02) v = 0.02;
        if (v > 1.0)  v = 1.0;

        int bh = (int)(v * 298.0);
        SDL_Rect bar = { x + 6, 92 + 304 - bh, 108, bh };
        SDL_SetRenderDrawColor(r, col[i][0], col[i][1], col[i][2], 255);
        SDL_RenderFillRect(r, &bar);

        draw_text(r, x + 38, 418, 2, 210, 225, 245, labels[i]);
    }

    /* Full-frame yellow border verifying 800x480 pixel-accurate scanout */
    SDL_SetRenderDrawColor(r, 255, 255, 0, 255);
    SDL_Rect border = { 2, 2, (int)o->w - 4, (int)o->h - 4 };
    SDL_RenderDrawRect(r, &border);
    SDL_RenderPresent(r);
}

/* ============================================================================
 * Screen 2: HDMI Monitor (1920x1080) — Full HD Dual-Trace Oscilloscope
 * ============================================================================
 */
static void draw_hdmi(struct drm_out *o, int idx, double t, double fps, double cpu_pct) {
    SDL_Renderer *r = o->bufs[idx].ren;

    /* Deep charcoal background */
    SDL_SetRenderDrawColor(r, 10, 14, 18, 255);
    SDL_RenderClear(r);

    /* Top Full HD status banner with live FPS and CPU load */
    SDL_Rect hdr = { 16, 16, (int)o->w - 32, 68 };
    SDL_SetRenderDrawColor(r, 20, 34, 42, 255);
    SDL_RenderFillRect(r, &hdr);

    draw_text(r, 72, 38, 3, 120, 240, 180, "MINI210S HDMI FULL HD 1920X1080");

    char hud[64];
    snprintf(hud, sizeof(hud), "FPS:%4.1f | CPU:%3.0f%%", fps, cpu_pct);
    draw_text(r, (int)o->w - 460, 38, 3, 255, 220, 90, hud);

    /* Green Full HD border + 4 corner squares proving pixel-exact 1920x1080 */
    SDL_SetRenderDrawColor(r, 40, 220, 120, 255);
    SDL_Rect border = { 8, 8, (int)o->w - 16, (int)o->h - 16 };
    SDL_RenderDrawRect(r, &border);
    SDL_Rect c1 = { 8, 8, 36, 36 };
    SDL_Rect c2 = { (int)o->w - 44, 8, 36, 36 };
    SDL_Rect c3 = { 8, (int)o->h - 44, 36, 36 };
    SDL_Rect c4 = { (int)o->w - 44, (int)o->h - 44, 36, 36 };
    SDL_RenderFillRect(r, &c1); SDL_RenderFillRect(r, &c2);
    SDL_RenderFillRect(r, &c3); SDL_RenderFillRect(r, &c4);

    /* Oscilloscope graticule */
    SDL_SetRenderDrawColor(r, 30, 50, 45, 255);
    for (int x = 120; x <= (int)o->w - 120; x += 120)
        SDL_RenderDrawLine(r, x, 110, x, (int)o->h - 90);
    for (int y = 110; y <= (int)o->h - 90; y += 100)
        SDL_RenderDrawLine(r, 120, y, (int)o->w - 120, y);

    /* Center horizontal axis */
    int cy = 110 + ((int)o->h - 200) / 2;
    SDL_SetRenderDrawColor(r, 60, 95, 85, 255);
    SDL_RenderDrawLine(r, 120, cy, (int)o->w - 120, cy);

    /* Trace 1 (Cyan): amplitude-modulated carrier */
    SDL_SetRenderDrawColor(r, 0, 230, 255, 255);
    int px = 120, py = cy;
    for (int x = 120; x <= (int)o->w - 120; x += 4) {
        double a = (x - 120) * 0.012 + t * 3.0;
        int y = cy - (int)(260.0 * sin(a) * cos(a * 0.23 + t * 0.5));
        if (x > 120) {
            SDL_RenderDrawLine(r, px, py, x, y);
            SDL_RenderDrawLine(r, px, py + 1, x, y + 1);
        }
        px = x; py = y;
    }

    /* Trace 2 (Amber): fundamental + 3rd harmonic */
    SDL_SetRenderDrawColor(r, 255, 160, 40, 255);
    px = 120; py = cy;
    for (int x = 120; x <= (int)o->w - 120; x += 4) {
        double a = (x - 120) * 0.008 - t * 2.1;
        int y = cy - (int)(180.0 * sin(a) + 90.0 * sin(3.0 * a));
        if (x > 120) {
            SDL_RenderDrawLine(r, px, py, x, y);
            SDL_RenderDrawLine(r, px, py + 1, x, y + 1);
        }
        px = x; py = y;
    }

    SDL_RenderPresent(r);
}

int main(int argc, char **argv) {
    /* Optional CLI argument: run duration in seconds (0 = run until Ctrl+C). */
    int duration = (argc > 1) ? atoi(argv[1]) : 0;

    signal(SIGINT,  on_sig);
    signal(SIGTERM, on_sig);

    int fd = open("/dev/dri/card0", O_RDWR | O_CLOEXEC);
    if (fd < 0) {
        perror("open /dev/dri/card0");
        return 1;
    }

    drmModeRes *res = drmModeGetResources(fd);
    if (!res) {
        perror("drmModeGetResources");
        close(fd);
        return 1;
    }

    /* Claim both independent CRTCs: FIMD (DPI-1 800x480) & Mixer (HDMI-A-1 1920x1080). */
    struct drm_out lcd, hdmi;
    int r_lcd  = setup_out(fd, res, DRM_MODE_CONNECTOR_DPI,   800,  480, 0, &lcd);
    int r_hdmi = setup_out(fd, res, DRM_MODE_CONNECTOR_HDMIA, 1920, 1080, lcd.crtc_id, &hdmi);
    printf("LCD  (DPI-1)   : ret=%d %ux%u (crtc=%u)\n", r_lcd,  lcd.w,  lcd.h,  lcd.crtc_id);
    printf("HDMI (HDMI-A-1): ret=%d %ux%u (crtc=%u)\n", r_hdmi, hdmi.w, hdmi.h, hdmi.crtc_id);
    fflush(stdout);

    struct cpu_meter cpu = {0};
    double t_start   = now_sec();
    double fps_t0    = t_start;
    int    fps_count = 0;
    double fps       = 0.0;

    while (running) {
        double now = now_sec();
        double elapsed = now - t_start;
        if (duration > 0 && elapsed >= (double)duration)
            break;

        cpu_meter_sample(&cpu, now);

        /* Render into the off-screen back buffer of each display and flip at VBlank. */
        if (r_lcd == 0) {
            int back = lcd.front ^ 1;
            draw_lcd(&lcd, back, elapsed, fps, cpu.usage_pct);
            present_out(fd, &lcd, back);
        }
        if (r_hdmi == 0) {
            int back = hdmi.front ^ 1;
            draw_hdmi(&hdmi, back, elapsed, fps, cpu.usage_pct);
            present_out(fd, &hdmi, back);
        }

        wait_flips(fd, &lcd, &hdmi);

        /* Update smoothed FPS counter every 0.5 s. */
        fps_count++;
        if (now - fps_t0 >= 0.5) {
            fps = (double)fps_count / (now - fps_t0);
            fps_t0 = now;
            fps_count = 0;
        }
    }

    cleanup_out(fd, &hdmi);
    cleanup_out(fd, &lcd);
    drmModeFreeResources(res);
    close(fd);
    return 0;
}