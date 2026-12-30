/*
 * Cairo Widget — Vector Weather Icons & Forecast Chart (Implementation)
 * =====================================================================
 * Draws sun, cloud, rain, snow, and storm icons using pure Cairo paths (with
 * explicit cairo_new_sub_path() before arcs to avoid stray connecting lines).
 */

#include "ui_weather.h"

#include <stdio.h>

void ui_weather_draw_icon(cairo_t *cr, double cx, double cy, double r, weather_icon_t icon)
{
    cairo_save(cr);

    if (icon == WEATHER_SUN || icon == WEATHER_PARTLY) {
        double sx = (icon == WEATHER_PARTLY) ? (cx - r * 0.25) : cx;
        double sy = (icon == WEATHER_PARTLY) ? (cy - r * 0.18) : cy;
        cairo_pattern_t *sg = cairo_pattern_create_radial(sx - r * 0.1, sy - r * 0.1, r * 0.08,
                                                          sx, sy, r * 0.62);
        cairo_pattern_add_color_stop_rgba(sg, 0.0, 1.00, 0.94, 0.54, 1.0);
        cairo_pattern_add_color_stop_rgba(sg, 0.6, 0.96, 0.62, 0.04, 1.0);
        cairo_pattern_add_color_stop_rgba(sg, 1.0, 0.96, 0.62, 0.04, 0.0);
        cairo_set_source(cr, sg);
        cairo_new_path(cr);
        cairo_arc(cr, sx, sy, r * 0.58, 0, 2 * M_PI);
        cairo_fill(cr);
        cairo_pattern_destroy(sg);
    }

    if (icon != WEATHER_SUN) {
        cairo_pattern_t *cg = cairo_pattern_create_linear(cx, cy - r * 0.3, cx, cy + r * 0.45);
        if (icon == WEATHER_STORM) {
            cairo_pattern_add_color_stop_rgb(cg, 0.0, 0.55, 0.60, 0.68);
            cairo_pattern_add_color_stop_rgb(cg, 1.0, 0.28, 0.33, 0.41);
        } else {
            cairo_pattern_add_color_stop_rgb(cg, 0.0, 0.95, 0.96, 0.98);
            cairo_pattern_add_color_stop_rgb(cg, 1.0, 0.58, 0.64, 0.72);
        }
        cairo_set_source(cr, cg);
        cairo_new_path(cr);
        cairo_arc(cr, cx - r * 0.22, cy + r * 0.12, r * 0.27, 0, 2 * M_PI);
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx + r * 0.10, cy + r * 0.04, r * 0.33, 0, 2 * M_PI);
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx + r * 0.40, cy + r * 0.15, r * 0.23, 0, 2 * M_PI);
        cairo_fill(cr);
        cairo_pattern_destroy(cg);
    }

    if (icon == WEATHER_RAIN || icon == WEATHER_STORM) {
        cairo_set_source_rgb(cr, 0.22, 0.74, 0.97);
        cairo_set_line_width(cr, 2.4);
        for (int i = -1; i <= 1; i++) {
            cairo_move_to(cr, cx + i * r * 0.32, cy + r * 0.44);
            cairo_line_to(cr, cx + i * r * 0.32 - r * 0.12, cy + r * 0.74);
        }
        cairo_stroke(cr);
    } else if (icon == WEATHER_SNOW) {
        cairo_set_source_rgb(cr, 0.88, 0.95, 1.0);
        for (int i = -1; i <= 1; i++) {
            cairo_arc(cr, cx + i * r * 0.32, cy + r * 0.58, 3.0, 0, 2 * M_PI);
            cairo_fill(cr);
        }
    }

    cairo_restore(cr);
}

void ui_weather_draw_curve(cairo_t *cr, ui_rect_t rect, const float hourly_temp[8])
{
    double x = rect.x, y = rect.y, w = rect.w, h = rect.h;
    static const char *hrs[8] = { "00h", "03h", "06h", "09h", "12h", "15h", "18h", "21h" };

    ui_rounded_rect(cr, x, y, w, h, 14.0);
    cairo_set_source_rgba(cr, 1, 1, 1, 0.05);
    cairo_fill_preserve(cr);
    cairo_set_source_rgba(cr, 1, 1, 1, 0.12);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 12.0);
    cairo_set_source_rgb(cr, 0.58, 0.64, 0.72);
    cairo_move_to(cr, x + 18.0, y + 24.0);
    cairo_show_text(cr, "EVOLUTION TEMPERATURE (24H)");

    float tmin = hourly_temp[0], tmax = hourly_temp[0];
    for (int i = 1; i < 8; i++) {
        if (hourly_temp[i] < tmin) tmin = hourly_temp[i];
        if (hourly_temp[i] > tmax) tmax = hourly_temp[i];
    }
    if (tmax - tmin < 4.0f) { tmin -= 2.0f; tmax += 2.0f; }

    double pad_x = 28.0;
    double py_top = y + 52.0;
    double py_bot = y + h - 34.0;
    double step_x = (w - 2.0 * pad_x) / 7.0;

    /* Curve glow + line */
    for (int pass = 0; pass < 2; pass++) {
        cairo_new_path(cr);
        for (int i = 0; i < 8; i++) {
            double px = x + pad_x + i * step_x;
            double frac = (hourly_temp[i] - tmin) / (tmax - tmin);
            double py = py_bot - frac * (py_bot - py_top);
            if (i == 0) cairo_move_to(cr, px, py);
            else cairo_line_to(cr, px, py);
        }
        if (pass == 0) {
            cairo_set_source_rgba(cr, 0.98, 0.75, 0.14, 0.25);
            cairo_set_line_width(cr, 7.0);
        } else {
            cairo_set_source_rgb(cr, 0.98, 0.75, 0.14);
            cairo_set_line_width(cr, 2.8);
        }
        cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
        cairo_stroke(cr);
    }

    for (int i = 0; i < 8; i++) {
        double px = x + pad_x + i * step_x;
        double frac = (hourly_temp[i] - tmin) / (tmax - tmin);
        double py = py_bot - frac * (py_bot - py_top);

        cairo_set_source_rgb(cr, 1.0, 0.94, 0.54);
        cairo_arc(cr, px, py, 3.8, 0, 2 * M_PI);
        cairo_fill(cr);

        char tbuf[16];
        snprintf(tbuf, sizeof(tbuf), "%.0f°", hourly_temp[i]);
        cairo_set_source_rgb(cr, 0.89, 0.91, 0.94);
        ui_draw_text_centered(cr, px, py - 13.0, tbuf, 11.0, true);

        cairo_set_source_rgb(cr, 0.45, 0.52, 0.62);
        ui_draw_text_centered(cr, px, y + h - 14.0, hrs[i], 10.5, false);
    }
}

void ui_weather_draw_day_card(cairo_t *cr, ui_rect_t rect, const weather_day_t *day)
{
    double x = rect.x, y = rect.y, w = rect.w, h = rect.h;

    ui_rounded_rect(cr, x, y, w, h, 14.0);
    cairo_set_source_rgba(cr, 1, 1, 1, 0.06);
    cairo_fill_preserve(cr);
    cairo_set_source_rgba(cr, 1, 1, 1, 0.12);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);

    cairo_set_source_rgb(cr, 0.58, 0.77, 0.99);
    ui_draw_text_centered(cr, x + w / 2.0, y + 22.0, day->day_label, 12.5, true);

    ui_weather_draw_icon(cr, x + w / 2.0, y + h * 0.46, 28.0, day->icon);

    char tbuf[32];
    snprintf(tbuf, sizeof(tbuf), "%.0f° / %.0f°", day->temp_max, day->temp_min);
    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    ui_draw_text_centered(cr, x + w / 2.0, y + h - 30.0, tbuf, 16.5, true);

    cairo_set_source_rgb(cr, 0.58, 0.64, 0.72);
    ui_draw_text_centered(cr, x + w / 2.0, y + h - 12.0, day->desc, 11.5, false);
}
