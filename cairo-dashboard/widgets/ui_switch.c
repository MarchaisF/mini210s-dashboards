/*
 * Cairo Widget — Illuminated Toggle Switch (Implementation)
 * =========================================================
 * Detects rising-edge touch events inside its bounding box and renders a
 * backlit industrial switch pill.
 */

#include "ui_switch.h"

bool ui_switch_handle(ui_switch_t *sw, const ui_input_t *in)
{
    if (in->just_down && ui_rect_contains(sw->rect, in->x, in->y)) {
        sw->state = !sw->state;
        return true;
    }
    return false;
}

void ui_switch_draw(cairo_t *cr, const ui_switch_t *sw)
{
    double x = sw->rect.x, y = sw->rect.y, w = sw->rect.w, h = sw->rect.h;
    bool on = sw->state;

    ui_rounded_rect(cr, x, y, w, h, 10.0);
    cairo_pattern_t *bg = cairo_pattern_create_linear(x, y, x, y + h);
    if (on) {
        cairo_pattern_add_color_stop_rgb(bg, 0.0, 0.12, 0.23, 0.37);
        cairo_pattern_add_color_stop_rgb(bg, 1.0, 0.06, 0.12, 0.21);
    } else {
        cairo_pattern_add_color_stop_rgb(bg, 0.0, 0.14, 0.17, 0.22);
        cairo_pattern_add_color_stop_rgb(bg, 1.0, 0.08, 0.10, 0.13);
    }
    cairo_set_source(cr, bg);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(bg);

    if (on)
        ui_set_color(cr, sw->on_color);
    else
        cairo_set_source_rgb(cr, 0.20, 0.25, 0.33);
    cairo_set_line_width(cr, 1.5);
    cairo_stroke(cr);

    /* Illuminated LED bar */
    ui_rounded_rect(cr, x + 16.0, y + 11.0, w - 32.0, 7.0, 3.0);
    if (on)
        ui_set_color(cr, sw->on_color);
    else
        cairo_set_source_rgb(cr, 0.12, 0.16, 0.23);
    cairo_fill(cr);

    if (on)
        cairo_set_source_rgb(cr, 0.88, 0.95, 1.0);
    else
        cairo_set_source_rgb(cr, 0.58, 0.64, 0.72);
    ui_draw_text_centered(cr, x + w / 2.0, y + h * 0.57, sw->label ? sw->label : "", 13.0, true);

    if (on)
        ui_set_color(cr, sw->on_color);
    else
        cairo_set_source_rgb(cr, 0.30, 0.35, 0.44);
    ui_draw_text_centered(cr, x + w / 2.0, y + h * 0.81, on ? "ON" : "OFF", 10.5, true);
}
