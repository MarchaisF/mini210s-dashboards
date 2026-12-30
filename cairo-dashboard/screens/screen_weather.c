/*
 * Cairo Dashboard — Screen 3: Weather Station
 * ===========================================
 * Displays current conditions (vector icon, temperature, wind, humidity),
 * a 24-hour temperature spline graph, and a 4-day forecast card row.
 */

#include "screens.h"
#include "../widgets/ui_weather.h"

#include <stdio.h>

void screen_weather_init(const weather_data_t *w)
{
    (void)w;
}

void screen_weather_update_draw(cairo_t *cr, const ui_input_t *in, weather_data_t *w, double dt)
{
    (void)in;
    (void)dt;

    /* Deep sky gradient */
    cairo_pattern_t *bg = cairo_pattern_create_linear(0, 42, 0, 480);
    cairo_pattern_add_color_stop_rgb(bg, 0.00, 0.06, 0.16, 0.26);
    cairo_pattern_add_color_stop_rgb(bg, 0.55, 0.07, 0.12, 0.20);
    cairo_pattern_add_color_stop_rgb(bg, 1.00, 0.04, 0.07, 0.11);
    cairo_set_source(cr, bg);
    cairo_rectangle(cr, 0, 42, 800, 438);
    cairo_fill(cr);
    cairo_pattern_destroy(bg);

    /* Main current weather card (top left) */
    ui_rounded_rect(cr, 24, 58, 360, 226, 16.0);
    cairo_set_source_rgba(cr, 1, 1, 1, 0.06);
    cairo_fill_preserve(cr);
    cairo_set_source_rgba(cr, 1, 1, 1, 0.12);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 13.0);
    cairo_set_source_rgb(cr, 0.58, 0.77, 0.99);
    cairo_move_to(cr, 42, 82);
    cairo_show_text(cr, w->city);

    cairo_set_font_size(cr, 11.0);
    cairo_set_source_rgb(cr, 0.58, 0.64, 0.72);
    cairo_move_to(cr, 260, 82);
    cairo_show_text(cr, w->live_data ? "OPEN-METEO LIVE" : "MODE DEMO");

    ui_weather_draw_icon(cr, 108, 152, 54.0, w->icon);

    char tbuf[32];
    snprintf(tbuf, sizeof(tbuf), "%.0f°", w->temp_c);
    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    ui_draw_text_centered(cr, 252, 146, tbuf, 60.0, true);

    cairo_set_source_rgb(cr, 0.58, 0.77, 0.99);
    ui_draw_text_centered(cr, 252, 194, w->desc, 16.0, false);

    char meta[96];
    snprintf(meta, sizeof(meta), "HUM %d%%   VENT %.0f km/h   %d hPa",
             w->humidity_pct, w->wind_kmh, w->pressure_hpa);
    cairo_select_font_face(cr, "Monospace", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 12.5);
    cairo_set_source_rgb(cr, 0.80, 0.84, 0.88);
    cairo_move_to(cr, 42, 262);
    cairo_show_text(cr, meta);

    /* 24h temperature curve (top right) */
    ui_weather_draw_curve(cr, (ui_rect_t){ 402, 58, 374, 226 }, w->hourly_temp);

    /* 4-day forecast cards (bottom) */
    for (int i = 0; i < 4; i++) {
        ui_rect_t r = { 24 + i * 191, 302, 179, 154 };
        ui_weather_draw_day_card(cr, r, &w->forecast[i]);
    }
}
