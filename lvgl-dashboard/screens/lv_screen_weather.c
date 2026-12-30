/*
 * LVGL Dashboard — Tab 3: Weather Station
 * =======================================
 * Renders current weather with vector pictograms, a 24-hour lv_chart curve,
 * and 4 daily forecast cards fed by common/weather_client.c.
 */

#include "lv_screens.h"

#include <stdio.h>

static lv_obj_t *create_weather_icon(lv_obj_t *parent, weather_icon_t icon, int32_t sz)
{
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_set_size(box, sz, sz);
    lv_obj_set_style_bg_opa(box, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(box, 0, 0);
    lv_obj_set_style_pad_all(box, 0, 0);
    lv_obj_remove_flag(box, LV_OBJ_FLAG_SCROLLABLE);

    if (icon == WEATHER_SUN || icon == WEATHER_PARTLY) {
        lv_obj_t *sun = lv_obj_create(box);
        int32_t sr = (icon == WEATHER_SUN) ? (sz * 62 / 100) : (sz * 46 / 100);
        lv_obj_set_size(sun, sr, sr);
        lv_obj_set_style_radius(sun, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(sun, lv_color_hex(0xf59e0b), 0);
        lv_obj_set_style_bg_grad_color(sun, lv_color_hex(0xfef08a), 0);
        lv_obj_set_style_bg_grad_dir(sun, LV_GRAD_DIR_VER, 0);
        lv_obj_set_style_border_width(sun, 0, 0);
        if (icon == WEATHER_SUN)
            lv_obj_center(sun);
        else
            lv_obj_set_pos(sun, sz * 8 / 100, sz * 8 / 100);
    }

    if (icon != WEATHER_SUN) {
        uint32_t c_top = (icon == WEATHER_STORM) ? 0x64748b : 0xf1f5f9;
        uint32_t c_bot = (icon == WEATHER_STORM) ? 0x334155 : 0x94a3b8;
        int32_t puffs[3][3] = {
            { sz * 14 / 100, sz * 36 / 100, sz * 34 / 100 },
            { sz * 32 / 100, sz * 26 / 100, sz * 42 / 100 },
            { sz * 58 / 100, sz * 38 / 100, sz * 30 / 100 }
        };
        for (int i = 0; i < 3; i++) {
            lv_obj_t *p = lv_obj_create(box);
            lv_obj_set_pos(p, puffs[i][0], puffs[i][1]);
            lv_obj_set_size(p, puffs[i][2], puffs[i][2]);
            lv_obj_set_style_radius(p, LV_RADIUS_CIRCLE, 0);
            lv_obj_set_style_bg_color(p, lv_color_hex(c_top), 0);
            lv_obj_set_style_bg_grad_color(p, lv_color_hex(c_bot), 0);
            lv_obj_set_style_bg_grad_dir(p, LV_GRAD_DIR_VER, 0);
            lv_obj_set_style_border_width(p, 0, 0);
        }
    }

    if (icon == WEATHER_RAIN || icon == WEATHER_STORM || icon == WEATHER_SNOW) {
        uint32_t col = (icon == WEATHER_SNOW) ? 0xe0f2fe : 0x38bdf8;
        for (int i = 0; i < 3; i++) {
            lv_obj_t *drop = lv_obj_create(box);
            lv_obj_set_pos(drop, sz * (26 + i * 20) / 100, sz * 76 / 100);
            lv_obj_set_size(drop, (icon == WEATHER_SNOW) ? 6 : 4, (icon == WEATHER_SNOW) ? 6 : 12);
            lv_obj_set_style_radius(drop, LV_RADIUS_CIRCLE, 0);
            lv_obj_set_style_bg_color(drop, lv_color_hex(col), 0);
            lv_obj_set_style_border_width(drop, 0, 0);
        }
    }
    return box;
}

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
    lv_obj_set_pos(city, 12, 4);

    lv_obj_t *main_ic = create_weather_icon(top, w->icon, 92);
    lv_obj_set_pos(main_ic, 16, 44);

    lv_obj_t *temp = lv_label_create(top);
    char tbuf[32];
    snprintf(tbuf, sizeof(tbuf), "%.0f C", w->temp_c);
    lv_label_set_text(temp, tbuf);
    lv_obj_set_style_text_font(temp, &lv_font_montserrat_40, 0);
    lv_obj_set_style_text_color(temp, lv_color_hex(0xffffff), 0);
    lv_obj_set_pos(temp, 128, 60);

    lv_obj_t *meta = lv_label_create(top);
    char mbuf[128];
    snprintf(mbuf, sizeof(mbuf), "%s\nHumidite : %d%%   |   Vent : %.0f km/h   |   Pression : %d hPa",
             w->desc, w->humidity_pct, w->wind_kmh, w->pressure_hpa);
    lv_label_set_text(meta, mbuf);
    lv_obj_set_style_text_font(meta, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(meta, lv_color_hex(0xcbd5e1), 0);
    lv_obj_set_pos(meta, 270, 62);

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
        lv_obj_align(dlbl, LV_ALIGN_TOP_MID, 0, 2);

        lv_obj_t *ic = create_weather_icon(card, w->forecast[i].icon, 68);
        lv_obj_align(ic, LV_ALIGN_CENTER, 0, -10);

        lv_obj_t *tlbl = lv_label_create(card);
        char dt[32];
        snprintf(dt, sizeof(dt), "%.0f / %.0f C", w->forecast[i].temp_max, w->forecast[i].temp_min);
        lv_label_set_text(tlbl, dt);
        lv_obj_set_style_text_font(tlbl, &lv_font_montserrat_20, 0);
        lv_obj_set_style_text_color(tlbl, lv_color_hex(0xffffff), 0);
        lv_obj_align(tlbl, LV_ALIGN_BOTTOM_MID, 0, -24);

        lv_obj_t *desc = lv_label_create(card);
        lv_label_set_text(desc, w->forecast[i].desc);
        lv_obj_set_style_text_color(desc, lv_color_hex(0x94a3b8), 0);
        lv_obj_align(desc, LV_ALIGN_BOTTOM_MID, 0, -2);
    }
}
