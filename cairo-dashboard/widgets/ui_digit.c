/*
 * Cairo Widget — OLED Digital Readout Box (Implementation)
 * ========================================================
 * Draws a recessed dark panel with subtle border and crisp bold value readout.
 */

#include "ui_digit.h"

#include <stdio.h>

void ui_digit_draw(cairo_t *cr, const ui_digit_t *d, double value)
{
    double x = d->rect.x, y = d->rect.y, w = d->rect.w, h = d->rect.h;

    ui_rounded_rect(cr, x, y, w, h, 8.0);
    cairo_set_source_rgb(cr, 0.04, 0.05, 0.08);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.17, 0.21, 0.27);
    cairo_set_line_width(cr, 1.5);
    cairo_stroke(cr);

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 11.0);
    cairo_set_source_rgb(cr, 0.45, 0.52, 0.62);
    cairo_move_to(cr, x + 12.0, y + 18.0);
    cairo_show_text(cr, d->label ? d->label : "");

    char buf[48];
    const char *fmt = d->fmt ? d->fmt : "%.1f";
    if (d->unit && d->unit[0]) {
        char num[32];
        snprintf(num, sizeof(num), fmt, value);
        snprintf(buf, sizeof(buf), "%s %s", num, d->unit);
    } else {
        snprintf(buf, sizeof(buf), fmt, value);
    }

    ui_color_t col = d->color;
    if (d->use_warn && value >= d->warn_val)
        col = (ui_color_t){ 0.94, 0.27, 0.27, 1.0 };

    cairo_select_font_face(cr, "Monospace", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, h * 0.40);
    /* Soft glow */
    cairo_set_source_rgba(cr, col.r, col.g, col.b, 0.22);
    cairo_move_to(cr, x + 13.0, y + h - 13.0);
    cairo_show_text(cr, buf);
    /* Crisp value */
    ui_set_color(cr, col);
    cairo_move_to(cr, x + 12.0, y + h - 14.0);
    cairo_show_text(cr, buf);
}
