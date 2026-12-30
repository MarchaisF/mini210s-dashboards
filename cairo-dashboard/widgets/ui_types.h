/*
 * Cairo Dashboard — Shared Geometry, Input & Drawing Helpers
 * ==========================================================
 * Common rectangle hit-testing, touch/pointer state (ui_input_t), rounded
 * rectangle path builder, and centered text rendering helpers.
 */

#ifndef UI_TYPES_H
#define UI_TYPES_H

#include <cairo/cairo.h>
#include <math.h>
#include <stdbool.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

typedef struct {
    double r, g, b, a;
} ui_color_t;

typedef struct {
    double x, y, w, h;
} ui_rect_t;

static inline bool ui_rect_contains(ui_rect_t r, double px, double py)
{
    return px >= r.x && px <= (r.x + r.w) && py >= r.y && py <= (r.y + r.h);
}

static inline void ui_set_color(cairo_t *cr, ui_color_t c)
{
    cairo_set_source_rgba(cr, c.r, c.g, c.b, c.a);
}

static inline void ui_rounded_rect(cairo_t *cr, double x, double y, double w, double h, double rad)
{
    double deg = M_PI / 180.0;
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - rad, y + rad,     rad, -90 * deg,   0 * deg);
    cairo_arc(cr, x + w - rad, y + h - rad, rad,   0 * deg,  90 * deg);
    cairo_arc(cr, x + rad,     y + h - rad, rad,  90 * deg, 180 * deg);
    cairo_arc(cr, x + rad,     y + rad,     rad, 180 * deg, 270 * deg);
    cairo_close_path(cr);
}

static inline void ui_draw_text_centered(cairo_t *cr, double cx, double cy,
                                         const char *text, double size, bool bold)
{
    cairo_text_extents_t ext;
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL,
                           bold ? CAIRO_FONT_WEIGHT_BOLD : CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, size);
    cairo_text_extents(cr, text, &ext);
    cairo_move_to(cr, cx - (ext.width / 2.0 + ext.x_bearing),
                  cy - (ext.height / 2.0 + ext.y_bearing));
    cairo_show_text(cr, text);
}

#endif /* UI_TYPES_H */
