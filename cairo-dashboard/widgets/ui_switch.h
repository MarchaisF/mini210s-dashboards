/*
 * Cairo Widget — Illuminated Toggle Switch (Public API)
 * =====================================================
 * Touch toggle button with ON/OFF state (used for Mini210s LED1..LED4).
 */

#ifndef UI_SWITCH_H
#define UI_SWITCH_H

#include "ui_types.h"
#include "../backend/display.h"

/*
 * Illuminated tactile push-toggle switch widget (Cairo 2D).
 */

typedef struct {
    ui_rect_t   rect;
    const char *label;
    ui_color_t  on_color;
    bool        state;
} ui_switch_t;

/* Returns true if the switch state changed on this frame */
bool ui_switch_handle(ui_switch_t *sw, const ui_input_t *in);
void ui_switch_draw(cairo_t *cr, const ui_switch_t *sw);

#endif /* UI_SWITCH_H */
