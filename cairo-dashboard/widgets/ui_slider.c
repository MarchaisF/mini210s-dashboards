/*
 * Cairo Widget — Touch Slider Control (Implementation)
 * ====================================================
 * Handles pointer press/drag hit-testing and draws a filled track with metallic
 * thumb knob (used for Mini210s 1-wire LCD backlight brightness).
 */

#include "ui_slider.h"

#include <stdio.h>

bool ui_slider_handle(ui_slider_t *sl, const ui_input_t *in)
{
    double tx = sl->rect.x + 20.0;
    double tw = sl->rect.w - 40.0;
    if (tw <= 1.0) return false;

    if (in->just_down && ui_rect_contains(sl->rect, in->x, in->y))
        sl->dragging = true;
    if (!in->pressed)
        sl->dragging = false;

    if (sl->dragging) {
        double frac = ((double)in->x - tx) / tw;
        if (frac < 0.0) frac = 0.0;
        if (frac > 1.0) frac = 1.0;
        double nv = sl->min_val + frac * (sl->max_val - sl->min_val);
        if (fabs(nv - sl->value) > 0.01) {
            sl->value = nv;
            return true;
        }
    }
    return false;
}

void ui_slider_draw(cairo_t *cr, const ui_slider_t *sl)
{
    double x = sl->rect.x, y = sl->rect.y, w = sl->rect.w, h = sl->rect.h;

    ui_rounded_rect(cr, x, y, w, h, 10.0);
    cairo_set_source_rgb(cr, 0.07, 0.09, 0.13);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.17, 0.21, 0.27);
    cairo_set_line_width(cr, 1.5);
    cairo_stroke(cr);

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 11.5);
    cairo_set_source_rgb(cr, 0.58, 0.64, 0.72);
    cairo_move_to(cr, x + 16.0, y + 22.0);
    cairo_show_text(cr, sl->label ? sl->label : "");

    char val_txt[32];
    snprintf(val_txt, sizeof(val_txt), "%.0f %s", sl->value, sl->unit ? sl->unit : "");
    ui_set_color(cr, sl->accent);
    cairo_move_to(cr, x + w - 68.0, y + 22.0);
    cairo_show_text(cr, val_txt);

    double tx = x + 20.0;
    double ty = y + h * 0.65;
    double tw = w - 40.0;
    double range = (sl->max_val > sl->min_val) ? (sl->max_val - sl->min_val) : 1.0;
    double frac  = (sl->value - sl->min_val) / range;
    if (frac < 0.0) frac = 0.0;
    if (frac > 1.0) frac = 1.0;

    /* Recessed track */
    ui_rounded_rect(cr, tx, ty - 5.0, tw, 10.0, 5.0);
    cairo_set_source_rgb(cr, 0.04, 0.05, 0.08);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.20, 0.25, 0.33);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);

    /* Active fill */
    if (frac > 0.02) {
        ui_rounded_rect(cr, tx, ty - 5.0, tw * frac, 10.0, 5.0);
        ui_set_color(cr, sl->accent);
        cairo_fill(cr);
    }

    /* Metallic thumb knob */
    double kx = tx + tw * frac;
    cairo_pattern_t *kg = cairo_pattern_create_radial(kx - 4, ty - 4, 2, kx, ty, 15);
    cairo_pattern_add_color_stop_rgb(kg, 0.00, 0.95, 0.96, 0.98);
    cairo_pattern_add_color_stop_rgb(kg, 0.55, 0.40, 0.45, 0.55);
    cairo_pattern_add_color_stop_rgb(kg, 1.00, 0.12, 0.16, 0.23);
    cairo_set_source(cr, kg);
    cairo_arc(cr, kx, ty, 14.0, 0, 2 * M_PI);
    cairo_fill(cr);
    cairo_pattern_destroy(kg);
}
