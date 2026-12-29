#ifndef CAIRO_DISPLAY_H
#define CAIRO_DISPLAY_H

#include <cairo/cairo.h>
#include <stdbool.h>

typedef struct {
    bool pressed;     /* true while finger/mouse button is held down */
    bool just_down;   /* true on the frame touch started */
    bool just_up;     /* true on the frame touch ended */
    int  x;
    int  y;
    bool quit;        /* true if window closed or ESC/Ctrl-C pressed */
} ui_input_t;

typedef struct ui_display ui_display_t;

ui_display_t *ui_display_open(const char *title, int width, int height);
cairo_t      *ui_display_begin_frame(ui_display_t *d);
void          ui_display_end_frame(ui_display_t *d);
void          ui_display_poll_input(ui_display_t *d, ui_input_t *in);
void          ui_display_close(ui_display_t *d);

#endif /* CAIRO_DISPLAY_H */
