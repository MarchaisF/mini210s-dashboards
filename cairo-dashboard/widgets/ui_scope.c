/*
 * Cairo Widget — Phosphor Oscilloscope (Implementation)
 * =====================================================
 * Draws a dark CRT-style graticule, Y-axis voltage labels, and a glowing
 * multi-pass trace from a circular sample ring buffer.
 */

#include "ui_scope.h"

#include <stdio.h>
#include <string.h>

void ui_scope_init(ui_scope_t *s, ui_rect_t rect, double min_val, double max_val,
                   const char *title, ui_color_t trace_color)
{
    memset(s, 0, sizeof(*s));
    s->rect        = rect;
    s->min_val     = min_val;
    s->max_val     = max_val;
    s->title       = title ? title : "OSCILLOSCOPE";
    s->trace_color = trace_color;
}

void ui_scope_push(ui_scope_t *s, double sample)
{
    s->samples[s->head] = sample;
    s->head = (s->head + 1) % UI_SCOPE_MAX_SAMPLES;
    if (s->count < UI_SCOPE_MAX_SAMPLES)
        s->count++;
}

void ui_scope_draw(cairo_t *cr, const ui_scope_t *s)
{
    double x = s->rect.x, y = s->rect.y, w = s->rect.w, h = s->rect.h;

    /* Dark CRT/phosphor bezel */
    ui_rounded_rect(cr, x, y, w, h, 10.0);
    cairo_set_source_rgb(cr, 0.03, 0.07, 0.05);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.18, 0.23, 0.31);
    cairo_set_line_width(cr, 2.0);
    cairo_stroke(cr);

    double px0 = x + 46.0, py0 = y + 28.0;
    double pw  = w - 56.0, ph  = h - 38.0;

    /* Graticule grid (10x6 divisions) */
    cairo_set_source_rgba(cr, s->trace_color.r, s->trace_color.g, s->trace_color.b, 0.16);
    cairo_set_line_width(cr, 1.0);
    for (int i = 0; i <= 10; i++) {
        double gx = px0 + (pw * i) / 10.0;
        cairo_move_to(cr, gx, py0);
        cairo_line_to(cr, gx, py0 + ph);
    }
    for (int j = 0; j <= 6; j++) {
        double gy = py0 + (ph * j) / 6.0;
        cairo_move_to(cr, px0, gy);
        cairo_line_to(cr, px0 + pw, gy);
    }
    cairo_stroke(cr);

    /* Y-axis numeric scale labels (top, 2/3, 1/3, bottom) */
    cairo_select_font_face(cr, "Monospace", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 9.5);
    cairo_set_source_rgba(cr, s->trace_color.r, s->trace_color.g, s->trace_color.b, 0.75);
    for (int j = 0; j <= 6; j += 2) {
        double gy = py0 + (ph * j) / 6.0;
        double v  = s->max_val - ((s->max_val - s->min_val) * j) / 6.0;
        char ylbl[16];
        if (s->max_val >= 1000.0)
            snprintf(ylbl, sizeof(ylbl), "%.1fV", v / 1000.0);
        else
            snprintf(ylbl, sizeof(ylbl), "%.0f", v);
        cairo_move_to(cr, x + 6.0, gy + 3.5);
        cairo_show_text(cr, ylbl);
    }

    /* Center dashed reference line */
    cairo_set_source_rgba(cr, s->trace_color.r, s->trace_color.g, s->trace_color.b, 0.28);
    cairo_move_to(cr, px0, py0 + ph / 2.0);
    cairo_line_to(cr, px0 + pw, py0 + ph / 2.0);
    cairo_stroke(cr);

    /* Header text + live Vmin/Vmax */
    double vmin = s->max_val, vmax = s->min_val;
    for (int i = 0; i < s->count; i++) {
        int idx = (s->head - s->count + i + UI_SCOPE_MAX_SAMPLES) % UI_SCOPE_MAX_SAMPLES;
        double v = s->samples[idx];
        if (v < vmin) vmin = v;
        if (v > vmax) vmax = v;
    }
    char hdr[96];
    if (s->count > 0)
        snprintf(hdr, sizeof(hdr), "%s   MIN:%.0f  MAX:%.0f", s->title, vmin, vmax);
    else
        snprintf(hdr, sizeof(hdr), "%s", s->title);

    cairo_select_font_face(cr, "Monospace", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 11.5);
    ui_set_color(cr, s->trace_color);
    cairo_move_to(cr, x + 14.0, y + 19.0);
    cairo_show_text(cr, hdr);

    if (s->count < 2)
        return;

    double range = (s->max_val > s->min_val) ? (s->max_val - s->min_val) : 1.0;

    /* Draw wide soft glow pass, then crisp core trace */
    for (int pass = 0; pass < 2; pass++) {
        cairo_new_path(cr);
        for (int i = 0; i < s->count; i++) {
            int idx = (s->head - s->count + i + UI_SCOPE_MAX_SAMPLES) % UI_SCOPE_MAX_SAMPLES;
            double v = s->samples[idx];
            if (v < s->min_val) v = s->min_val;
            if (v > s->max_val) v = s->max_val;
            double frac = (v - s->min_val) / range;
            double sx = px0 + (double)i * pw / (double)(UI_SCOPE_MAX_SAMPLES - 1);
            double sy = py0 + ph - frac * ph;
            if (i == 0)
                cairo_move_to(cr, sx, sy);
            else
                cairo_line_to(cr, sx, sy);
        }
        if (pass == 0) {
            cairo_set_source_rgba(cr, s->trace_color.r, s->trace_color.g, s->trace_color.b, 0.25);
            cairo_set_line_width(cr, 6.0);
        } else {
            ui_set_color(cr, s->trace_color);
            cairo_set_line_width(cr, 2.2);
        }
        cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
        cairo_stroke(cr);
    }
}
