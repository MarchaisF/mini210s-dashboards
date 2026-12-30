/*
 * Cairo Widget — Illuminated Status LED Indicator (Implementation)
 * ================================================================
 * Draws a radial-gradient glowing LED lens when active and a dim unlit lens
 * when inactive, with a centered caption below.
 */

#include "ui_led.h"

void ui_led_draw(cairo_t *cr, const ui_led_t *led, bool on)
{
    double cx = led->cx, cy = led->cy, r = led->radius;

    /* Outer glow when lit */
    if (on) {
        cairo_pattern_t *gl = cairo_pattern_create_radial(cx, cy, r * 0.4, cx, cy, r * 2.0);
        cairo_pattern_add_color_stop_rgba(gl, 0.0, led->color.r, led->color.g, led->color.b, 0.55);
        cairo_pattern_add_color_stop_rgba(gl, 1.0, led->color.r, led->color.g, led->color.b, 0.0);
        cairo_set_source(cr, gl);
        cairo_arc(cr, cx, cy, r * 2.0, 0, 2 * M_PI);
        cairo_fill(cr);
        cairo_pattern_destroy(gl);
    }

    /* Chrome bezel ring */
    cairo_pattern_t *bz = cairo_pattern_create_linear(cx - r, cy - r, cx + r, cy + r);
    cairo_pattern_add_color_stop_rgb(bz, 0.0, 0.72, 0.76, 0.82);
    cairo_pattern_add_color_stop_rgb(bz, 0.5, 0.25, 0.29, 0.36);
    cairo_pattern_add_color_stop_rgb(bz, 1.0, 0.60, 0.65, 0.72);
    cairo_set_source(cr, bz);
    cairo_arc(cr, cx, cy, r + 2.5, 0, 2 * M_PI);
    cairo_fill(cr);
    cairo_pattern_destroy(bz);

    /* Dome lens */
    cairo_pattern_t *dm = cairo_pattern_create_radial(cx - r * 0.3, cy - r * 0.3, r * 0.1,
                                                      cx, cy, r);
    if (on) {
        cairo_pattern_add_color_stop_rgb(dm, 0.0, 1.0, 1.0, 1.0);
        cairo_pattern_add_color_stop_rgb(dm, 0.35, led->color.r, led->color.g, led->color.b);
        cairo_pattern_add_color_stop_rgb(dm, 1.0, led->color.r * 0.45, led->color.g * 0.45, led->color.b * 0.45);
    } else {
        cairo_pattern_add_color_stop_rgb(dm, 0.0, led->color.r * 0.32, led->color.g * 0.32, led->color.b * 0.32);
        cairo_pattern_add_color_stop_rgb(dm, 1.0, 0.08, 0.10, 0.14);
    }
    cairo_set_source(cr, dm);
    cairo_arc(cr, cx, cy, r, 0, 2 * M_PI);
    cairo_fill(cr);
    cairo_pattern_destroy(dm);

    /* Label to the right of LED */
    if (led->label && led->label[0]) {
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 12.0);
        if (on)
            cairo_set_source_rgb(cr, 0.95, 0.97, 1.0);
        else
            cairo_set_source_rgb(cr, 0.58, 0.64, 0.72);
        cairo_move_to(cr, cx + r + 8.0, cy + 4.5);
        cairo_show_text(cr, led->label);
    }
}
