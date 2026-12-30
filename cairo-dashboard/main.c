/*
 * FriendlyARM Mini210s — Cairo 2D Embedded Dashboard Entry Point
 * ==============================================================
 *
 * Implements a 3-tab industrial/realistic dashboard (800x480) rendered via
 * libcairo2 without requiring a 3D GPU or display server:
 *   - Tab 0 (LABO & SCOPE) : analog gauge, live oscilloscope, OLED readout,
 *                            CPU bargraph, LED1..LED4 switches, K1..K4 inputs,
 *                            and 1-wire backlight slider.
 *   - Tab 1 (AUTO CLUSTER) : animated RPM and speed needle gauges with gear,
 *                            coolant, and fuel telemetry.
 *   - Tab 2 (METEO)        : current weather, 24h temperature curve, and 4-day
 *                            forecast (demo mode or live Open-Meteo API).
 *
 * The display backend is selected at build time (see Makefile):
 *   - backend/display_fbdev.c : direct /dev/fb0 + Goodix GT801 evdev on Mini210s
 *   - backend/display_sdl2.c  : desktop SDL2 preview window + mouse on PC
 */

#define _GNU_SOURCE
#include "backend/display.h"
#include "screens/screens.h"
#include "widgets/ui_types.h"
#include "../common/mini210s_hw.h"
#include "../common/weather_client.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define SCREEN_W 800
#define SCREEN_H 480

typedef enum {
    TAB_LAB = 0,
    TAB_AUTO,
    TAB_WEATHER,
    TAB_COUNT
} tab_id_t;

/* Monotonic clock helper (seconds) used for frame delta-time and FPS tracking. */
static double now_sec(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

/*
 * Draw the persistent 42px top navigation bar containing:
 *   - 3 screen selector tabs (left)
 *   - Live FPS & system CPU load badge (center-right)
 *   - Hardware / Simulation mode toggle button (right)
 */
static void draw_top_bar(cairo_t *cr, tab_id_t *active_tab, mini210s_hw_t *hw,
                         const ui_input_t *in, double fps, double cpu_pct)
{
    static const char *labels[TAB_COUNT] = { "LABO & SCOPE", "AUTO CLUSTER", "METEO" };

    /* Top bar background and bottom 1px separator line */
    cairo_set_source_rgb(cr, 0.05, 0.07, 0.10);
    cairo_rectangle(cr, 0, 0, SCREEN_W, 42);
    cairo_fill(cr);

    cairo_set_source_rgb(cr, 0.17, 0.21, 0.27);
    cairo_set_line_width(cr, 1.0);
    cairo_move_to(cr, 0, 42);
    cairo_line_to(cr, SCREEN_W, 42);
    cairo_stroke(cr);

    /* Render the 3 screen tabs and handle touch/click hit-testing */
    for (int i = 0; i < TAB_COUNT; i++) {
        ui_rect_t r = { 10 + i * 160, 5, 150, 32 };
        if (in->just_down && ui_rect_contains(r, in->x, in->y))
            *active_tab = (tab_id_t)i;

        bool act = (*active_tab == (tab_id_t)i);
        ui_rounded_rect(cr, r.x, r.y, r.w, r.h, 7.0);
        if (act)
            cairo_set_source_rgb(cr, 0.12, 0.44, 0.92);
        else
            cairo_set_source_rgb(cr, 0.11, 0.14, 0.19);
        cairo_fill(cr);

        cairo_set_source_rgb(cr, act ? 1.0 : 0.72, act ? 1.0 : 0.77, act ? 1.0 : 0.84);
        ui_draw_text_centered(cr, r.x + r.w / 2.0, r.y + r.h / 2.0, labels[i], 12.0, true);
    }

    /* Live performance HUD: smoothed FPS + /proc/stat CPU load */
    char perf[40];
    snprintf(perf, sizeof(perf), "%.0f FPS | CPU %.0f%%", fps, cpu_pct);
    ui_rounded_rect(cr, 495, 5, 120, 32, 7.0);
    cairo_set_source_rgb(cr, 0.08, 0.11, 0.16);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 0.95, 0.86, 0.38);
    ui_draw_text_centered(cr, 555.0, 21.0, perf, 10.5, true);

    /* Hardware / Simulation toggle button */
    ui_rect_t sim_r = { 622, 5, 168, 32 };
    if (in->just_down && ui_rect_contains(sim_r, in->x, in->y))
        mini210s_hw_set_sim(hw, !hw->sim_mode);

    ui_rounded_rect(cr, sim_r.x, sim_r.y, sim_r.w, sim_r.h, 7.0);
    if (hw->sim_mode)
        cairo_set_source_rgb(cr, 0.35, 0.24, 0.08);
    else
        cairo_set_source_rgb(cr, 0.08, 0.33, 0.20);
    cairo_fill(cr);

    cairo_set_source_rgb(cr, 0.95, 0.97, 1.0);
    ui_draw_text_centered(cr, sim_r.x + sim_r.w / 2.0, sim_r.y + sim_r.h / 2.0,
                          hw->sim_mode ? "MODE: SIMULATION" : "MODE: MATERIEL", 11.5, true);
}

int main(int argc, char **argv)
{
    const char *city = "Paris, FR";
    double lat = 48.8566, lon = 2.3522;
    bool fetch_live = false;

    /* Optional CLI arguments for live Open-Meteo weather forecasts */
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--city") == 0 && i + 1 < argc) city = argv[++i];
        else if (strcmp(argv[i], "--lat") == 0 && i + 1 < argc) lat = atof(argv[++i]);
        else if (strcmp(argv[i], "--lon") == 0 && i + 1 < argc) lon = atof(argv[++i]);
        else if (strcmp(argv[i], "--live-weather") == 0) fetch_live = true;
    }

    /* Probe Mini210s sysfs peripherals (ADC, LEDs, backlight, buttons, CPU). */
    mini210s_hw_t hw;
    mini210s_hw_init(&hw);

    weather_data_t weather;
    if (fetch_live)
        weather_fetch_open_meteo(&weather, city, lat, lon);
    else
        weather_load_demo(&weather, city);

    /* Open framebuffer (/dev/fb0) or SDL2 preview window. */
    ui_display_t *disp = ui_display_open("Mini210s Cairo Dashboard (800x480)", SCREEN_W, SCREEN_H);
    if (!disp)
        return 1;

    screen_lab_init(&hw);
    screen_auto_init();
    screen_weather_init(&weather);

    tab_id_t tab = TAB_LAB;
    double prev_t = now_sec();
    double fps_t0 = prev_t;
    double cpu_t0 = prev_t;
    int    fps_frames = 0;
    double fps = 0.0;
    double cpu_pct = 0.0;

    ui_input_t in;
    memset(&in, 0, sizeof(in));

    /* Main render loop (~15 FPS target to keep single-core Cortex-A8 cool). */
    while (!in.quit) {
        double cur_t = now_sec();
        double dt = cur_t - prev_t;
        if (dt > 0.1) dt = 0.033; /* Clamp dt after pauses/stalls */
        prev_t = cur_t;

        /* Refresh /proc/stat CPU load at ~2 Hz. */
        if (cur_t - cpu_t0 >= 0.5) {
            cpu_pct = mini210s_hw_read_cpu_pct(&hw);
            cpu_t0 = cur_t;
        }

        ui_display_poll_input(disp, &in);
        cairo_t *cr = ui_display_begin_frame(disp);

        draw_top_bar(cr, &tab, &hw, &in, fps, cpu_pct);
        if (tab == TAB_LAB)
            screen_lab_update_draw(cr, &in, &hw, dt);
        else if (tab == TAB_AUTO)
            screen_auto_update_draw(cr, &in, &hw, dt);
        else
            screen_weather_update_draw(cr, &in, &weather, dt);

        ui_display_end_frame(disp);

        /* Compute smoothed FPS over 0.5 s windows. */
        fps_frames++;
        if (cur_t - fps_t0 >= 0.5) {
            fps = (double)fps_frames / (cur_t - fps_t0);
            fps_t0 = cur_t;
            fps_frames = 0;
        }

        /* Target ~15 FPS (~66 ms per frame) for low Cortex-A8 CPU usage. */
        double frame_ms = (now_sec() - cur_t) * 1000.0;
        if (frame_ms < 66.0)
            usleep((useconds_t)((66.0 - frame_ms) * 1000.0));
    }

    screen_lab_destroy();
    screen_auto_destroy();
    ui_display_close(disp);
    return 0;
}
