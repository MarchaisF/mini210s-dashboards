/*
 * Cairo Widget — Touch Slider Control (Public API)
 * ================================================
 * Horizontal touch/mouse slider (0.0..1.0) with drag tracking and live readout.
 */

#ifndef UI_SLIDER_H
#define UI_SLIDER_H

#include "ui_types.h"
#include "../backend/display.h"

/*
 * Metallic horizontal touch slider widget (Cairo 2D).
 */

typedef struct {
    ui_rect_t   rect;
    const char *label;
    const char *unit;
    double      min_val;
    double      max_val;
    double      value;
    ui_color_t  accent;
    bool        dragging;
} ui_slider_t;

/* Returns true if value changed on this frame */
bool ui_slider_handle(ui_slider_t *sl, const ui_input_t *in);
void ui_slider_draw(cairo_t *cr, const ui_slider_t *sl);

#endif /* UI_SLIDER_H */
