/*
 * Cairo Widget — Segmented Bargraph (Implementation)
 * ==================================================
 * Renders an industrial segmented meter bar with threshold coloring and value text.
 */

#include "ui_bargraph.h"

#include <stdio.h>

void ui_bargraph_draw(cairo_t *cr, const ui_bargraph_t *b, double value)
{
    double x = b->rect.x, y = b->rect.y, w = b->rect.w, h = b->rect.h;
    int segs = b->segments > 0 ? b->segments : 16;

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
    cairo_show_text(cr, b->label ? b->label : "");

    char pct_txt[16];
    snprintf(pct_txt, sizeof(pct_txt), "%.0f%%", value);
    cairo_set_source_rgb(cr, 0.80, 0.84, 0.88);
    cairo_move_to(cr, x + w - 42.0, y + 18.0);
    cairo_show_text(cr, pct_txt);

    double range = (b->max_val > b->min_val) ? (b->max_val - b->min_val) : 1.0;
    double frac  = (value - b->min_val) / range;
    if (frac < 0.0) frac = 0.0;
    if (frac > 1.0) frac = 1.0;
    int active = (int)(frac * segs + 0.5);

    double pad = 12.0;
    double gap = 3.0;
    double sw  = (w - 2.0 * pad - gap * (segs - 1)) / segs;
    double sh  = h - 38.0;
    double sy  = y + 26.0;

    for (int i = 0; i < segs; i++) {
        double sx = x + pad + i * (sw + gap);
        bool on = (i < active);
        double pos = (double)i / (double)segs;
        if (on) {
            if (pos >= 0.80)
                cairo_set_source_rgb(cr, 0.94, 0.27, 0.27);
            else if (pos >= 0.60)
                cairo_set_source_rgb(cr, 0.96, 0.62, 0.04);
            else
                cairo_set_source_rgb(cr, 0.13, 0.77, 0.37);
        } else {
            cairo_set_source_rgb(cr, 0.12, 0.16, 0.23);
        }
        ui_rounded_rect(cr, sx, sy, sw, sh, 2.0);
        cairo_fill(cr);
    }
}
