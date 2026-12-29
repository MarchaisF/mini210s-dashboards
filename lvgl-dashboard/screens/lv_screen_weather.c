#include "lv_screens.h"

#include <stdio.h>

void lv_screen_weather_create(lv_obj_t *parent, const weather_data_t *w)
{
    lv_obj_set_style_pad_all(parent, 12, 0);
    lv_obj_set_style_bg_color(parent, lv_color_hex(0x0f172a), 0);

    /* Top current weather card */
    lv_obj_t *top = lv_obj_create(parent);
    lv_obj_set_pos(top, 4, 4);
    lv_obj_set_size(top, 764, 175);
    lv_obj_set_style_bg_color(top, lv_color_hex(0x1e293b), 0);
    lv_obj_set_style_radius(top, 16, 0);
    lv_obj_set_style_border_width(top, 0, 0);

    lv_obj_t *city = lv_label_create(top);
    char hdr[96];
    snprintf(hdr, sizeof(hdr), "%s  (%s)", w->city, w->live_data ? "Open-Meteo Live" : "Mode Demo");
    lv_label_set_text(city, hdr);
    lv_obj_set_style_text_font(city, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(city, lv_color_hex(0x93c5fd), 0);
    lv_obj_set_pos(city, 12, 6);

    lv_obj_t *temp = lv_label_create(top);
    char tbuf[32];
    snprintf(tbuf, sizeof(tbuf), "%.0f C", w->temp_c);
    lv_label_set_text(temp, tbuf);
    lv_obj_set_style_text_font(temp, &lv_font_montserrat_40, 0);
    lv_obj_set_style_text_color(temp, lv_color_hex(0xffffff), 0);
    lv_obj_set_pos(temp, 16, 52);

    lv_obj_t *meta = lv_label_create(top);
    char mbuf[128];
    snprintf(mbuf, sizeof(mbuf), "%s\nHumidite : %d%%   |   Vent : %.0f km/h   |   Pression : %d hPa",
             w->desc, w->humidity_pct, w->wind_kmh, w->pressure_hpa);
    lv_label_set_text(meta, mbuf);
    lv_obj_set_style_text_font(meta, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(meta, lv_color_hex(0xcbd5e1), 0);
    lv_obj_set_pos(meta, 180, 62);

    /* Bottom 4-day forecast cards */
    for (int i = 0; i < 4; i++) {
        lv_obj_t *card = lv_obj_create(parent);
        lv_obj_set_pos(card, 4 + i * 193, 194);
        lv_obj_set_size(card, 183, 196);
        lv_obj_set_style_bg_color(card, lv_color_hex(0x1e293b), 0);
        lv_obj_set_style_radius(card, 16, 0);
        lv_obj_set_style_border_width(card, 0, 0);

        lv_obj_t *dlbl = lv_label_create(card);
        lv_label_set_text(dlbl, w->forecast[i].day_label);
        lv_obj_set_style_text_font(dlbl, &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_color(dlbl, lv_color_hex(0x38bdf8), 0);
        lv_obj_align(dlbl, LV_ALIGN_TOP_MID, 0, 8);

        lv_obj_t *tlbl = lv_label_create(card);
        char dt[32];
        snprintf(dt, sizeof(dt), "%.0f / %.0f C", w->forecast[i].temp_max, w->forecast[i].temp_min);
        lv_label_set_text(tlbl, dt);
        lv_obj_set_style_text_font(tlbl, &lv_font_montserrat_20, 0);
        lv_obj_set_style_text_color(tlbl, lv_color_hex(0xffffff), 0);
        lv_obj_align(tlbl, LV_ALIGN_CENTER, 0, 4);

        lv_obj_t *desc = lv_label_create(card);
        lv_label_set_text(desc, w->forecast[i].desc);
        lv_obj_set_style_text_color(desc, lv_color_hex(0x94a3b8), 0);
        lv_obj_align(desc, LV_ALIGN_BOTTOM_MID, 0, -14);
    }
}
