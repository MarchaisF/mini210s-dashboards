/*
 * Cairo Widget — OLED Digital Readout Box (Public API)
 * ====================================================
 * High-contrast dark numeric display panel with label and engineering unit.
 */

#ifndef UI_DIGIT_H
#define UI_DIGIT_H

#include "ui_types.h"

/*
 * Recessed OLED digital readout widget (Cairo 2D).
 */

typedef struct {
    ui_rect_t   rect;
    const char *label;
    const char *unit;
    const char *fmt;       /* printf format, e.g. "%.2f" or "%.0f" */
    ui_color_t  color;
    double      warn_val;  /* optional alarm threshold (turns red when >= warn_val) */
    bool        use_warn;
} ui_digit_t;

void ui_digit_draw(cairo_t *cr, const ui_digit_t *d, double value);

#endif /* UI_DIGIT_H */
