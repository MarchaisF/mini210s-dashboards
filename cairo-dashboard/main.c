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

static double now_sec(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static void draw_top_bar(cairo_t *cr, tab_id_t *active_tab, mini210s_hw_t *hw, const ui_input_t *in)
{
    static const char *labels[TAB_COUNT] = { "LABO & SCOPE", "AUTO CLUSTER", "METEO" };

    cairo_set_source_rgb(cr, 0.05, 0.07, 0.10);
    cairo_rectangle(cr, 0, 0, SCREEN_W, 42);
    cairo_fill(cr);

    cairo_set_source_rgb(cr, 0.17, 0.21, 0.27);
    cairo_set_line_width(cr, 1.0);
    cairo_move_to(cr, 0, 42);
    cairo_line_to(cr, SCREEN_W, 42);
    cairo_stroke(cr);

    for (int i = 0; i < TAB_COUNT; i++) {
        ui_rect_t r = { 10 + i * 165, 5, 155, 32 };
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

    /* Hardware / Simulation toggle button */
    ui_rect_t sim_r = { 620, 5, 170, 32 };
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

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--city") == 0 && i + 1 < argc) city = argv[++i];
        else if (strcmp(argv[i], "--lat") == 0 && i + 1 < argc) lat = atof(argv[++i]);
        else if (strcmp(argv[i], "--lon") == 0 && i + 1 < argc) lon = atof(argv[++i]);
        else if (strcmp(argv[i], "--live-weather") == 0) fetch_live = true;
    }

    mini210s_hw_t hw;
    mini210s_hw_init(&hw);

    weather_data_t weather;
    if (fetch_live)
        weather_fetch_open_meteo(&weather, city, lat, lon);
    else
        weather_load_demo(&weather, city);

    ui_display_t *disp = ui_display_open("Mini210s Cairo Dashboard (800x480)", SCREEN_W, SCREEN_H);
    if (!disp)
        return 1;

    screen_lab_init(&hw);
    screen_auto_init();
    screen_weather_init(&weather);

    tab_id_t tab = TAB_LAB;
    double prev_t = now_sec();
    ui_input_t in;
    memset(&in, 0, sizeof(in));

    while (!in.quit) {
        double cur_t = now_sec();
        double dt = cur_t - prev_t;
        if (dt > 0.1) dt = 0.033;
        prev_t = cur_t;

        ui_display_poll_input(disp, &in);
        cairo_t *cr = ui_display_begin_frame(disp);

        draw_top_bar(cr, &tab, &hw, &in);
        if (tab == TAB_LAB)
            screen_lab_update_draw(cr, &in, &hw, dt);
        else if (tab == TAB_AUTO)
            screen_auto_update_draw(cr, &in, &hw, dt);
        else
            screen_weather_update_draw(cr, &in, &weather, dt);

        ui_display_end_frame(disp);

        /* Target ~20 FPS (~50 ms per frame) to keep ARM Cortex-A8 CPU load low */
        double frame_ms = (now_sec() - cur_t) * 1000.0;
        if (frame_ms < 50.0)
            usleep((useconds_t)((50.0 - frame_ms) * 1000.0));
    }

    screen_lab_destroy();
    screen_auto_destroy();
    ui_display_close(disp);
    return 0;
}
