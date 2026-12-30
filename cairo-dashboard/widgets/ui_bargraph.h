/*
 * Cairo Widget — Segmented Horizontal/Vertical Bargraph (Public API)
 * ==================================================================
 * Displays a 0..100% normalized level with green/amber/red color thresholds.
 */

#ifndef UI_BARGRAPH_H
#define UI_BARGRAPH_H

#include "ui_types.h"

/*
 * Segmented VU-meter / bargraph widget (Cairo 2D).
 */

typedef struct {
    ui_rect_t   rect;
    const char *label;
    double      min_val;
    double      max_val;
    int         segments;
} ui_bargraph_t;

void ui_bargraph_draw(cairo_t *cr, const ui_bargraph_t *b, double value);

#endif /* UI_BARGRAPH_H */
