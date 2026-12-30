/*
 * Cairo Widget — Illuminated Status LED Indicator (Public API)
 * ============================================================
 * Circular status lamp (used for Mini210s K1..K4 push-button feedback).
 */

#ifndef UI_LED_H
#define UI_LED_H

#include "ui_types.h"

/*
 * Realistic glass-dome indicator LED widget (Cairo 2D).
 */

typedef struct {
    double      cx, cy;
    double      radius;
    const char *label;
    ui_color_t  color;
} ui_led_t;

void ui_led_draw(cairo_t *cr, const ui_led_t *led, bool on);

#endif /* UI_LED_H */
