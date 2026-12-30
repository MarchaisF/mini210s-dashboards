/*
 * Cairo Widget — Realistic Analog Dial Gauge (Implementation)
 * ===========================================================
 * Pre-renders the static dial background (brushed bezel, tick marks, labels,
 * glass reflection) into a cached Cairo surface for high performance on
 * Cortex-A8, and only redraws the dynamic needle and digital readout per frame.
 */

#include "ui_gauge.h"

#include <stdio.h>
#include <string.h>

void ui_gauge_init(ui_gauge_t *g, double cx, double cy, double radius,
                   double min_val, double max_val, double warn_val,
                   const char *title, const char *unit, ui_color_t accent)
{
    memset(g, 0, sizeof(*g));
    g->cx              = cx;
    g->cy              = cy;
    g->radius          = radius;
    g->min_val         = min_val;
    g->max_val         = max_val;
    g->warn_val        = warn_val;
    g->major_ticks     = 8;
    g->minor_per_major = 5;
    g->label_divisor   = (max_val >= 2000.0) ? 1000.0 : 1.0;
    g->tick_fmt        = "%.0f";
    g->title           = title ? title : "";
    g->unit            = unit ? unit : "";
    g->accent          = accent;
}

static void build_static_cache(ui_gauge_t *g)
{
    int sz = (int)(g->radius * 2.0 + 16.0);
    double cx = sz / 2.0;
    double cy = sz / 2.0;
    double R  = g->radius;

    if (g->bg_cache)
        cairo_surface_destroy(g->bg_cache);
    g->bg_cache = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, sz, sz);
    g->cached_radius = R;

    cairo_t *cr = cairo_create(g->bg_cache);

    /* Soft outer drop shadow */
    cairo_pattern_t *sh = cairo_pattern_create_radial(cx, cy + 4, R * 0.85, cx, cy + 4, R + 7);
    cairo_pattern_add_color_stop_rgba(sh, 0.0, 0, 0, 0, 0.65);
    cairo_pattern_add_color_stop_rgba(sh, 1.0, 0, 0, 0, 0.0);
    cairo_set_source(cr, sh);
    cairo_arc(cr, cx, cy + 4, R + 7, 0, 2 * M_PI);
    cairo_fill(cr);
    cairo_pattern_destroy(sh);

    /* Brushed aluminum outer bezel */
    cairo_pattern_t *bz = cairo_pattern_create_linear(cx - R, cy - R, cx + R, cy + R);
    cairo_pattern_add_color_stop_rgb(bz, 0.00, 0.60, 0.64, 0.70);
    cairo_pattern_add_color_stop_rgb(bz, 0.28, 0.23, 0.26, 0.30);
    cairo_pattern_add_color_stop_rgb(bz, 0.55, 0.81, 0.84, 0.88);
    cairo_pattern_add_color_stop_rgb(bz, 0.82, 0.16, 0.18, 0.21);
    cairo_pattern_add_color_stop_rgb(bz, 1.00, 0.46, 0.50, 0.55);
    cairo_set_source(cr, bz);
    cairo_arc(cr, cx, cy, R, 0, 2 * M_PI);
    cairo_fill(cr);
    cairo_pattern_destroy(bz);

    /* Inner dark metallic rim */
    cairo_pattern_t *rim = cairo_pattern_create_linear(cx, cy - R, cx, cy + R);
    cairo_pattern_add_color_stop_rgb(rim, 0.0, 0.08, 0.09, 0.11);
    cairo_pattern_add_color_stop_rgb(rim, 1.0, 0.22, 0.25, 0.31);
    cairo_set_source(cr, rim);
    cairo_arc(cr, cx, cy, R * 0.91, 0, 2 * M_PI);
    cairo_fill(cr);
    cairo_pattern_destroy(rim);

    /* Deep radial dial face */
    cairo_pattern_t *face = cairo_pattern_create_radial(cx, cy - R * 0.25, R * 0.08, cx, cy, R * 0.87);
    cairo_pattern_add_color_stop_rgb(face, 0.00, 0.13, 0.16, 0.20);
    cairo_pattern_add_color_stop_rgb(face, 0.70, 0.07, 0.08, 0.11);
    cairo_pattern_add_color_stop_rgb(face, 1.00, 0.03, 0.04, 0.06);
    cairo_set_source(cr, face);
    cairo_arc(cr, cx, cy, R * 0.86, 0, 2 * M_PI);
    cairo_fill(cr);
    cairo_pattern_destroy(face);

    const double start_a = M_PI * 0.75;
    const double end_a   = M_PI * 2.25;
    const double span    = end_a - start_a;
    const double range   = (g->max_val > g->min_val) ? (g->max_val - g->min_val) : 1.0;

    /* Normal & redline arcs */
    double warn_frac = (g->warn_val - g->min_val) / range;
    if (warn_frac < 0.0) warn_frac = 0.0;
    if (warn_frac > 1.0) warn_frac = 1.0;
    double warn_a = start_a + warn_frac * span;

    cairo_set_line_width(cr, R * 0.055);
    cairo_set_source_rgba(cr, g->accent.r, g->accent.g, g->accent.b, 0.22);
    cairo_arc(cr, cx, cy, R * 0.75, start_a, warn_a);
    cairo_stroke(cr);

    cairo_set_source_rgba(cr, 0.94, 0.27, 0.27, 0.80);
    cairo_arc(cr, cx, cy, R * 0.75, warn_a, end_a);
    cairo_stroke(cr);

    /* Ticks & scale labels */
    int total_ticks = g->major_ticks * g->minor_per_major;
    for (int i = 0; i <= total_ticks; i++) {
        double frac = (double)i / (double)total_ticks;
        double a    = start_a + frac * span;
        bool major  = (i % g->minor_per_major) == 0;
        double v    = g->min_val + frac * range;
        double r1   = R * (major ? 0.68 : 0.73);
        double r2   = R * 0.81;

        cairo_move_to(cr, cx + cos(a) * r1, cy + sin(a) * r1);
        cairo_line_to(cr, cx + cos(a) * r2, cy + sin(a) * r2);
        cairo_set_line_width(cr, major ? 2.4 : 1.1);
        if (v >= g->warn_val)
            cairo_set_source_rgb(cr, 0.94, 0.27, 0.27);
        else if (major)
            cairo_set_source_rgb(cr, 0.89, 0.91, 0.94);
        else
            cairo_set_source_rgb(cr, 0.39, 0.45, 0.55);
        cairo_stroke(cr);

        if (major) {
            char buf[16];
            double printed = v / (g->label_divisor > 0.0 ? g->label_divisor : 1.0);
            snprintf(buf, sizeof(buf), g->tick_fmt ? g->tick_fmt : "%.0f", printed);
            double rt = R * 0.54;
            if (v >= g->warn_val)
                cairo_set_source_rgb(cr, 0.97, 0.44, 0.44);
            else
                cairo_set_source_rgb(cr, 0.80, 0.84, 0.88);
            ui_draw_text_centered(cr, cx + cos(a) * rt, cy + sin(a) * rt,
                                  buf, R * 0.115, true);
        }
    }

    /* Title */
    cairo_set_source_rgb(cr, 0.58, 0.64, 0.72);
    ui_draw_text_centered(cr, cx, cy - R * 0.23, g->title, R * 0.095, true);

    /* Recessed digital LCD box */
    double rw = R * 0.72, rh = R * 0.23;
    ui_rounded_rect(cr, cx - rw / 2.0, cy + R * 0.35, rw, rh, 5.0);
    cairo_set_source_rgb(cr, 0.03, 0.05, 0.07);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.20, 0.25, 0.33);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);

    cairo_destroy(cr);
}

void ui_gauge_draw(cairo_t *cr, ui_gauge_t *g, double value)
{
    if (!g->bg_cache || g->cached_radius != g->radius)
        build_static_cache(g);

    int sz = cairo_image_surface_get_width(g->bg_cache);
    double cx = g->cx, cy = g->cy, R = g->radius;

    /* Blit cached static dial */
    cairo_set_source_surface(cr, g->bg_cache, cx - sz / 2.0, cy - sz / 2.0);
    cairo_paint(cr);

    /* Digital readout inside recessed LCD box */
    char txt[32];
    snprintf(txt, sizeof(txt), "%.0f %s", value, g->unit);
    ui_set_color(cr, g->accent);
    ui_draw_text_centered(cr, cx, cy + R * 0.465, txt, R * 0.135, true);

    /* Dynamic needle */
    const double start_a = M_PI * 0.75;
    const double span    = M_PI * 1.50;
    double clamped = value;
    if (clamped < g->min_val) clamped = g->min_val;
    if (clamped > g->max_val) clamped = g->max_val;
    double frac = (g->max_val > g->min_val)
                  ? (clamped - g->min_val) / (g->max_val - g->min_val) : 0.0;
    double na = start_a + frac * span;

    cairo_save(cr);
    cairo_translate(cr, cx, cy);
    cairo_rotate(cr, na);

    /* Needle drop shadow */
    cairo_set_source_rgba(cr, 0, 0, 0, 0.45);
    cairo_move_to(cr, -R * 0.18 + 2, -3.5 + 3);
    cairo_line_to(cr,  R * 0.74 + 2, -1.2 + 3);
    cairo_line_to(cr,  R * 0.74 + 2,  1.2 + 3);
    cairo_line_to(cr, -R * 0.18 + 2,  3.5 + 3);
    cairo_close_path(cr);
    cairo_fill(cr);

    /* Red illuminated needle */
    cairo_set_source_rgb(cr, 1.0, 0.23, 0.19);
    cairo_move_to(cr, -R * 0.18, -3.5);
    cairo_line_to(cr,  R * 0.74, -1.2);
    cairo_line_to(cr,  R * 0.74,  1.2);
    cairo_line_to(cr, -R * 0.18,  3.5);
    cairo_close_path(cr);
    cairo_fill(cr);
    cairo_restore(cr);

    /* Metallic center cap */
    cairo_pattern_t *cap = cairo_pattern_create_radial(cx - 4, cy - 4, 2, cx, cy, R * 0.13);
    cairo_pattern_add_color_stop_rgb(cap, 0.0, 0.89, 0.91, 0.94);
    cairo_pattern_add_color_stop_rgb(cap, 0.5, 0.28, 0.33, 0.41);
    cairo_pattern_add_color_stop_rgb(cap, 1.0, 0.06, 0.09, 0.16);
    cairo_set_source(cr, cap);
    cairo_arc(cr, cx, cy, R * 0.12, 0, 2 * M_PI);
    cairo_fill(cr);
    cairo_pattern_destroy(cap);

    /* Subtle upper glass glare */
    cairo_save(cr);
    cairo_translate(cr, cx, cy - R * 0.34);
    cairo_scale(cr, R * 0.65, R * 0.40);
    cairo_pattern_t *gl = cairo_pattern_create_linear(0, -1, 0, 1);
    cairo_pattern_add_color_stop_rgba(gl, 0.0, 1, 1, 1, 0.15);
    cairo_pattern_add_color_stop_rgba(gl, 0.7, 1, 1, 1, 0.02);
    cairo_pattern_add_color_stop_rgba(gl, 1.0, 1, 1, 1, 0.00);
    cairo_set_source(cr, gl);
    cairo_arc(cr, 0, 0, 1.0, 0, 2 * M_PI);
    cairo_fill(cr);
    cairo_pattern_destroy(gl);
    cairo_restore(cr);
}

void ui_gauge_destroy(ui_gauge_t *g)
{
    if (g && g->bg_cache) {
        cairo_surface_destroy(g->bg_cache);
        g->bg_cache = NULL;
    }
}
