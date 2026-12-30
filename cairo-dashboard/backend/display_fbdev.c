/*
 * Cairo Dashboard — Native Linux Framebuffer (/dev/fb0) & evdev Backend
 * =====================================================================
 * Renders Cairo frames into an off-screen ARGB32 image surface and copies the
 * completed frame in a single memcpy() to the mmap'd /dev/fb0 buffer to
 * minimize tearing and CPU overhead on the single-core S5PV210 Cortex-A8.
 * Also silences the fbcon text cursor (KD_GRAPHICS + cursor_blink=0) and reads
 * calibrated absolute touch coordinates from Goodix GT801 via /dev/input/event*.
 */

#define _GNU_SOURCE
#include "display.h"
#include "../../common/mini210s_hw.h"

#include <fcntl.h>
#include <linux/fb.h>
#include <linux/input.h>
#include <linux/kd.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

static volatile sig_atomic_t g_stop = 0;

static void on_sigint(int sig)
{
    (void)sig;
    g_stop = 1;
}

struct ui_display {
    int  fb_fd;
    int  tty_fd;
    int  touch_fd;
    int  width;
    int  height;
    int  fb_stride;
    size_t fb_size;
    uint8_t *fb_mem;

    cairo_surface_t *surface;
    cairo_t         *cr;

    int  touch_min_x, touch_max_x;
    int  touch_min_y, touch_max_y;
    int  cur_x, cur_y;
    bool cur_pressed;
    bool prev_pressed;
};

static void probe_touch_axis(int fd, int code, int *min_v, int *max_v, int fallback_max)
{
    struct input_absinfo abs;
    if (ioctl(fd, EVIOCGABS(code), &abs) == 0 && abs.maximum > abs.minimum) {
        *min_v = abs.minimum;
        *max_v = abs.maximum;
    } else {
        *min_v = 0;
        *max_v = fallback_max;
    }
}

ui_display_t *ui_display_open(const char *title, int width, int height)
{
    (void)title;
    signal(SIGINT, on_sigint);
    signal(SIGTERM, on_sigint);

    ui_display_t *d = calloc(1, sizeof(*d));
    if (!d)
        return NULL;

    d->fb_fd    = open("/dev/fb0", O_RDWR);
    d->tty_fd   = -1;
    d->touch_fd = -1;
    if (d->fb_fd < 0) {
        perror("open(/dev/fb0)");
        free(d);
        return NULL;
    }

    /* Hide Linux fbcon blinking console cursor ('_') while dashboard runs */
    int cfd = open("/sys/class/graphics/fbcon/cursor_blink", O_WRONLY);
    if (cfd >= 0) {
        ssize_t r = write(cfd, "0\n", 2);
        (void)r;
        close(cfd);
    }
    d->tty_fd = open("/dev/tty1", O_RDWR);
    if (d->tty_fd >= 0)
        ioctl(d->tty_fd, KDSETMODE, KD_GRAPHICS);

    struct fb_var_screeninfo vinfo;
    struct fb_fix_screeninfo finfo;
    if (ioctl(d->fb_fd, FBIOGET_VSCREENINFO, &vinfo) < 0 ||
        ioctl(d->fb_fd, FBIOGET_FSCREENINFO, &finfo) < 0) {
        perror("fbdev ioctl");
        close(d->fb_fd);
        free(d);
        return NULL;
    }

    d->width     = (int)vinfo.xres;
    d->height    = (int)vinfo.yres;
    d->fb_stride = (int)finfo.line_length;
    d->fb_size   = (size_t)finfo.line_length * vinfo.yres;
    d->fb_mem    = mmap(NULL, d->fb_size, PROT_READ | PROT_WRITE, MAP_SHARED, d->fb_fd, 0);
    if (d->fb_mem == MAP_FAILED) {
        perror("mmap(/dev/fb0)");
        close(d->fb_fd);
        free(d);
        return NULL;
    }

    /* Render into RAM surface (800x480 ARGB32) then blit to /dev/fb0 for tear-free output */
    d->surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, width, height);
    d->cr      = cairo_create(d->surface);

    char touch_dev[64];
    if (mini210s_hw_find_touch_dev(touch_dev, sizeof(touch_dev)) == 0) {
        d->touch_fd = open(touch_dev, O_RDONLY | O_NONBLOCK);
        if (d->touch_fd >= 0) {
            probe_touch_axis(d->touch_fd, ABS_MT_POSITION_X, &d->touch_min_x, &d->touch_max_x, width - 1);
            probe_touch_axis(d->touch_fd, ABS_MT_POSITION_Y, &d->touch_min_y, &d->touch_max_y, height - 1);
            /* If kernel touchscreen-swapped-x-y swapped absinfo limits to portrait
             * while reporting landscape coordinates, normalize to display dimensions. */
            if (d->touch_max_x == height - 1 && d->touch_max_y == width - 1) {
                d->touch_max_x = width - 1;
                d->touch_max_y = height - 1;
            }
            fprintf(stderr, "[fbdev] Touchscreen: %s (X:%d..%d Y:%d..%d)\n",
                    touch_dev, d->touch_min_x, d->touch_max_x, d->touch_min_y, d->touch_max_y);
        }
    }

    return d;
}

cairo_t *ui_display_begin_frame(ui_display_t *d)
{
    return d->cr;
}

void ui_display_end_frame(ui_display_t *d)
{
    cairo_surface_flush(d->surface);
    const uint8_t *src = cairo_image_surface_get_data(d->surface);
    int src_stride     = cairo_image_surface_get_stride(d->surface);
    int sw             = cairo_image_surface_get_width(d->surface);
    int sh             = cairo_image_surface_get_height(d->surface);

    int copy_h = sh < d->height ? sh : d->height;
    int copy_w = (sw < d->width ? sw : d->width) * 4;
    if (copy_w > d->fb_stride)
        copy_w = d->fb_stride;

    if (src_stride == d->fb_stride && copy_w == d->fb_stride) {
        memcpy(d->fb_mem, src, (size_t)copy_h * (size_t)d->fb_stride);
    } else {
        for (int y = 0; y < copy_h; y++) {
            memcpy(d->fb_mem + (size_t)y * (size_t)d->fb_stride,
                   src + (size_t)y * (size_t)src_stride,
                   (size_t)copy_w);
        }
    }
}

static int scale_axis(int raw, int min_v, int max_v, int out_max)
{
    if (max_v <= min_v) return raw;
    int v = (raw - min_v) * (out_max - 1) / (max_v - min_v);
    if (v < 0) v = 0;
    if (v >= out_max) v = out_max - 1;
    return v;
}

void ui_display_poll_input(ui_display_t *d, ui_input_t *in)
{
    bool saw_down = false;
    bool saw_up   = false;

    if (d->touch_fd >= 0) {
        struct input_event ev;
        while (read(d->touch_fd, &ev, sizeof(ev)) == (ssize_t)sizeof(ev)) {
            if (ev.type == EV_ABS) {
                if (ev.code == ABS_MT_POSITION_X || ev.code == ABS_X) {
                    d->cur_x = scale_axis(ev.value, d->touch_min_x, d->touch_max_x, d->width);
                } else if (ev.code == ABS_MT_POSITION_Y || ev.code == ABS_Y) {
                    d->cur_y = scale_axis(ev.value, d->touch_min_y, d->touch_max_y, d->height);
                } else if (ev.code == ABS_MT_TRACKING_ID) {
                    bool down = (ev.value >= 0);
                    if (down && !d->cur_pressed) saw_down = true;
                    if (!down && d->cur_pressed) saw_up   = true;
                    d->cur_pressed = down;
                }
            } else if (ev.type == EV_KEY && ev.code == BTN_TOUCH) {
                bool down = (ev.value != 0);
                if (down && !d->cur_pressed) saw_down = true;
                if (!down && d->cur_pressed) saw_up   = true;
                d->cur_pressed = down;
            }
        }
    }

    in->x         = d->cur_x;
    in->y         = d->cur_y;
    in->pressed   = d->cur_pressed;
    in->just_down = saw_down || (d->cur_pressed && !d->prev_pressed);
    in->just_up   = saw_up   || (!d->cur_pressed && d->prev_pressed);
    in->quit      = (g_stop != 0);
    d->prev_pressed = d->cur_pressed;
}

void ui_display_close(ui_display_t *d)
{
    if (!d) return;
    if (d->tty_fd >= 0) {
        ioctl(d->tty_fd, KDSETMODE, KD_TEXT);
        close(d->tty_fd);
    }
    int cfd = open("/sys/class/graphics/fbcon/cursor_blink", O_WRONLY);
    if (cfd >= 0) {
        ssize_t r = write(cfd, "1\n", 2);
        (void)r;
        close(cfd);
    }
    if (d->touch_fd >= 0) close(d->touch_fd);
    if (d->cr) cairo_destroy(d->cr);
    if (d->surface) cairo_surface_destroy(d->surface);
    if (d->fb_mem && d->fb_mem != MAP_FAILED) munmap(d->fb_mem, d->fb_size);
    if (d->fb_fd >= 0) close(d->fb_fd);
    free(d);
}
