/*
 * Cairo Widget — Realistic Analog Dial Gauge (Public API)
 * =======================================================
 * Configurable circular instrument gauge with metallic bezel, custom tick
 * steps, colored warning/redline arcs, and smooth damped needle animation.
 */

#ifndef UI_GAUGE_H
#define UI_GAUGE_H

#include "ui_types.h"

/*
 * Photorealistic metallic analog gauge widget (Cairo 2D).
 * Caches the static bezel, dial face, warning arc, and tick marks on an
 * off-screen Cairo surface so redrawing the animated needle takes < 1 ms
 * on an ARM Cortex-A8.
 */

typedef struct {
    double      cx, cy;         /* Center coordinates */
    double      radius;         /* Outer bezel radius in pixels */
    double      min_val;
    double      max_val;
    double      warn_val;       /* Start of red warning zone */
    int         major_ticks;    /* Number of major scale divisions (e.g. 8) */
    int         minor_per_major;/* Sub-ticks per major division (e.g. 5) */
    double      label_divisor;  /* Divide printed tick numbers by this (e.g. 1000 for RPM x1000) */
    const char *tick_fmt;       /* printf format for major tick labels (default "%.0f") */
    const char *title;
    const char *unit;
    ui_color_t  accent;         /* Digital inset accent color */

    /* Internal static dial cache (managed automatically) */
    cairo_surface_t *bg_cache;
    double           cached_radius;
} ui_gauge_t;

void ui_gauge_init(ui_gauge_t *g, double cx, double cy, double radius,
                   double min_val, double max_val, double warn_val,
                   const char *title, const char *unit, ui_color_t accent);
void ui_gauge_draw(cairo_t *cr, ui_gauge_t *g, double value);
void ui_gauge_destroy(ui_gauge_t *g);

#endif /* UI_GAUGE_H */
