/*
 * Cairo Widget — Phosphor Oscilloscope (Public API)
 * =================================================
 * Rolling ring-buffer waveform plotter with configurable Y-axis range and grid.
 */

#ifndef UI_SCOPE_H
#define UI_SCOPE_H

#include "ui_types.h"

#define UI_SCOPE_MAX_SAMPLES 160

/*
 * Real-time phosphor oscilloscope widget (Cairo 2D).
 */

typedef struct {
    ui_rect_t   rect;
    double      min_val;
    double      max_val;
    const char *title;
    ui_color_t  trace_color;
    double      samples[UI_SCOPE_MAX_SAMPLES];
    int         head;
    int         count;
} ui_scope_t;

void ui_scope_init(ui_scope_t *s, ui_rect_t rect, double min_val, double max_val,
                   const char *title, ui_color_t trace_color);
void ui_scope_push(ui_scope_t *s, double sample);
void ui_scope_draw(cairo_t *cr, const ui_scope_t *s);

#endif /* UI_SCOPE_H */
