/*
 * Cairo Dashboard — PC Desktop SDL2 Preview Backend
 * =================================================
 * Wraps a Cairo ARGB32 image surface in a streaming SDL2 texture so the exact
 * 800x480 Mini210s dashboard can be developed and tested on a host PC with
 * mouse input instead of the Goodix GT801 touchscreen.
 */

#include "display.h"

#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>

struct ui_display {
    SDL_Window      *win;
    SDL_Renderer    *ren;
    SDL_Texture     *tex;
    cairo_surface_t *surface;
    cairo_t         *cr;
    int              width;
    int              height;
    bool             prev_pressed;
    bool             cur_pressed;
    int              cur_x;
    int              cur_y;
    bool             quit;
};

ui_display_t *ui_display_open(const char *title, int width, int height)
{
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init error: %s\n", SDL_GetError());
        return NULL;
    }

    ui_display_t *d = calloc(1, sizeof(*d));
    if (!d) return NULL;
    d->width  = width;
    d->height = height;

    d->win = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              width, height, SDL_WINDOW_SHOWN);
    if (!d->win) {
        fprintf(stderr, "SDL_CreateWindow error: %s\n", SDL_GetError());
        free(d);
        SDL_Quit();
        return NULL;
    }

    d->ren = SDL_CreateRenderer(d->win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!d->ren)
        d->ren = SDL_CreateRenderer(d->win, -1, SDL_RENDERER_SOFTWARE);

    d->tex     = SDL_CreateTexture(d->ren, SDL_PIXELFORMAT_ARGB8888,
                                   SDL_TEXTUREACCESS_STREAMING, width, height);
    d->surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, width, height);
    d->cr      = cairo_create(d->surface);
    return d;
}

cairo_t *ui_display_begin_frame(ui_display_t *d)
{
    return d->cr;
}

void ui_display_end_frame(ui_display_t *d)
{
    cairo_surface_flush(d->surface);
    SDL_UpdateTexture(d->tex, NULL,
                      cairo_image_surface_get_data(d->surface),
                      cairo_image_surface_get_stride(d->surface));
    SDL_RenderCopy(d->ren, d->tex, NULL, NULL);
    SDL_RenderPresent(d->ren);
}

void ui_display_poll_input(ui_display_t *d, ui_input_t *in)
{
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) {
            d->quit = true;
        } else if (ev.type == SDL_KEYDOWN && ev.key.keysym.sym == SDLK_ESCAPE) {
            d->quit = true;
        } else if (ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_LEFT) {
            d->cur_pressed = true;
            d->cur_x = ev.button.x;
            d->cur_y = ev.button.y;
        } else if (ev.type == SDL_MOUSEBUTTONUP && ev.button.button == SDL_BUTTON_LEFT) {
            d->cur_pressed = false;
            d->cur_x = ev.button.x;
            d->cur_y = ev.button.y;
        } else if (ev.type == SDL_MOUSEMOTION) {
            d->cur_x = ev.motion.x;
            d->cur_y = ev.motion.y;
        }
    }

    in->x         = d->cur_x;
    in->y         = d->cur_y;
    in->pressed   = d->cur_pressed;
    in->just_down = (d->cur_pressed && !d->prev_pressed);
    in->just_up   = (!d->cur_pressed && d->prev_pressed);
    in->quit      = d->quit;
    d->prev_pressed = d->cur_pressed;
}

void ui_display_close(ui_display_t *d)
{
    if (!d) return;
    if (d->cr) cairo_destroy(d->cr);
    if (d->surface) cairo_surface_destroy(d->surface);
    if (d->tex) SDL_DestroyTexture(d->tex);
    if (d->ren) SDL_DestroyRenderer(d->ren);
    if (d->win) SDL_DestroyWindow(d->win);
    SDL_Quit();
    free(d);
}
