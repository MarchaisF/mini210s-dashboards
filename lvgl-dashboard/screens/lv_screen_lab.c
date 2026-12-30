/*
 * LVGL Dashboard — Tab 1: Lab & Oscilloscope
 * ==========================================
 * Builds a Material Dark control screen featuring an lv_arc voltage gauge,
 * lv_chart rolling oscilloscope, lv_bar CPU load meter, 4 LED1..LED4 switches,
 * 4 K1..K4 lv_led push-button indicators, and a 1-wire backlight lv_slider.
 */

#include "lv_screens.h"
#include "../widgets/lv_mini_widgets.h"

#include <stdio.h>

static lv_mini_arc_gauge_t g_arc;
static lv_mini_scope_t     g_scope;
static lv_obj_t           *g_bl_label = NULL;
static lv_obj_t           *g_cpu_bar  = NULL;
static lv_obj_t           *g_cpu_lbl  = NULL;
static lv_obj_t           *g_key_leds[4] = {0};
static mini210s_hw_t      *g_hw = NULL;
static double              g_cpu_timer = 0.0;

static void on_led_switch(lv_event_t *e)
{
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    lv_obj_t *sw = lv_event_get_target(e);
    bool on = lv_obj_has_state(sw, LV_STATE_CHECKED);
    if (g_hw)
        mini210s_hw_set_led(g_hw, idx, on);
}

static void on_bl_slider(lv_event_t *e)
{
    lv_obj_t *sl = lv_event_get_target(e);
    int pct = (int)lv_slider_get_value(sl);
    if (g_hw)
        mini210s_hw_set_backlight(g_hw, pct);
    if (g_bl_label) {
        char buf[32];
        snprintf(buf, sizeof(buf), "Luminosite : %d%%", pct);
        lv_label_set_text(g_bl_label, buf);
    }
}

void lv_screen_lab_create(lv_obj_t *parent, mini210s_hw_t *hw)
{
    g_hw = hw;
    lv_obj_set_style_pad_all(parent, 12, 0);
    lv_obj_set_style_bg_color(parent, lv_color_hex(0x12141a), 0);

    /* Top left: Flat Arc Gauge */
    lv_obj_t *card_arc = lv_obj_create(parent);
    lv_obj_set_pos(card_arc, 4, 2);
    lv_obj_set_size(card_arc, 250, 232);
    lv_obj_set_style_bg_color(card_arc, lv_color_hex(0x1c1f29), 0);
    lv_obj_set_style_radius(card_arc, 16, 0);
    lv_obj_set_style_border_width(card_arc, 0, 0);
    g_arc = lv_mini_arc_gauge_create(card_arc, 188, 0, 3300, 0x8b5cf6, "ADC AIN0", "mV");
    lv_obj_center(g_arc.arc);

    /* Top right: Oscilloscope Chart */
    lv_obj_t *card_sc = lv_obj_create(parent);
    lv_obj_set_pos(card_sc, 268, 2);
    lv_obj_set_size(card_sc, 500, 232);
    lv_obj_set_style_bg_color(card_sc, lv_color_hex(0x1c1f29), 0);
    lv_obj_set_style_radius(card_sc, 16, 0);
    lv_obj_set_style_border_width(card_sc, 0, 0);
    lv_obj_t *sc_lbl = lv_label_create(card_sc);
    lv_label_set_text(sc_lbl, "Oscilloscope ADC AIN0 (0..3.3 V)");
    lv_obj_set_pos(sc_lbl, 6, -4);
    g_scope = lv_mini_scope_create(card_sc, 466, 180, 0, 3300, 0x38bdf8);
    lv_obj_align(g_scope.chart, LV_ALIGN_BOTTOM_MID, 0, 2);

    /* Middle left: 4 LED Switches */
    lv_obj_t *card_sw = lv_obj_create(parent);
    lv_obj_set_pos(card_sw, 4, 242);
    lv_obj_set_size(card_sw, 376, 98);
    lv_obj_set_style_bg_color(card_sw, lv_color_hex(0x1c1f29), 0);
    lv_obj_set_style_radius(card_sw, 16, 0);
    lv_obj_set_style_border_width(card_sw, 0, 0);

    for (int i = 0; i < 4; i++) {
        lv_obj_t *sw = lv_switch_create(card_sw);
        lv_obj_set_pos(sw, 10 + i * 88, 6);
        lv_obj_set_size(sw, 62, 34);
        if (mini210s_hw_get_led(hw, i))
            lv_obj_add_state(sw, LV_STATE_CHECKED);
        lv_obj_add_event_cb(sw, on_led_switch, LV_EVENT_VALUE_CHANGED, (void *)(intptr_t)i);

        lv_obj_t *lbl = lv_label_create(card_sw);
        char name[16];
        snprintf(name, sizeof(name), "LED %d", i + 1);
        lv_label_set_text(lbl, name);
        lv_obj_set_pos(lbl, 18 + i * 88, 46);
    }

    /* Middle right: Backlight Slider + CPU Load Bargraph */
    lv_obj_t *card_sl = lv_obj_create(parent);
    lv_obj_set_pos(card_sl, 394, 242);
    lv_obj_set_size(card_sl, 374, 98);
    lv_obj_set_style_bg_color(card_sl, lv_color_hex(0x1c1f29), 0);
    lv_obj_set_style_radius(card_sl, 16, 0);
    lv_obj_set_style_border_width(card_sl, 0, 0);
    lv_obj_set_style_pad_all(card_sl, 8, 0);

    g_bl_label = lv_label_create(card_sl);
    char bbuf[32];
    snprintf(bbuf, sizeof(bbuf), "Luminosite : %d%%", mini210s_hw_get_backlight(hw));
    lv_label_set_text(g_bl_label, bbuf);
    lv_obj_set_pos(g_bl_label, 4, -2);

    lv_obj_t *sl = lv_slider_create(card_sl);
    lv_obj_set_size(sl, 338, 10);
    lv_obj_set_pos(sl, 8, 22);
    lv_slider_set_range(sl, 0, 100);
    lv_slider_set_value(sl, mini210s_hw_get_backlight(hw), LV_ANIM_OFF);
    lv_obj_add_event_cb(sl, on_bl_slider, LV_EVENT_VALUE_CHANGED, NULL);

    g_cpu_lbl = lv_label_create(card_sl);
    lv_label_set_text(g_cpu_lbl, "Charge CPU : 0%");
    lv_obj_set_style_text_color(g_cpu_lbl, lv_color_hex(0x94a3b8), 0);
    lv_obj_set_pos(g_cpu_lbl, 4, 42);

    g_cpu_bar = lv_bar_create(card_sl);
    lv_obj_set_size(g_cpu_bar, 342, 14);
    lv_obj_set_pos(g_cpu_bar, 6, 64);
    lv_bar_set_range(g_cpu_bar, 0, 100);
    lv_bar_set_value(g_cpu_bar, 0, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(g_cpu_bar, lv_color_hex(0x2d3242), LV_PART_MAIN);
    lv_obj_set_style_bg_color(g_cpu_bar, lv_color_hex(0x22c55e), LV_PART_INDICATOR);
    lv_obj_set_style_radius(g_cpu_bar, 6, LV_PART_MAIN);
    lv_obj_set_style_radius(g_cpu_bar, 6, LV_PART_INDICATOR);

    /* Bottom bar: 4 physical board button indicator LEDs (K1..K4) */
    lv_obj_t *card_keys = lv_obj_create(parent);
    lv_obj_set_pos(card_keys, 4, 348);
    lv_obj_set_size(card_keys, 764, 52);
    lv_obj_set_style_bg_color(card_keys, lv_color_hex(0x1c1f29), 0);
    lv_obj_set_style_radius(card_keys, 12, 0);
    lv_obj_set_style_border_width(card_keys, 0, 0);
    lv_obj_set_style_pad_all(card_keys, 0, 0);

    lv_obj_t *klbl = lv_label_create(card_keys);
    lv_label_set_text(klbl, "BOUTONS CARTE :");
    lv_obj_set_style_text_color(klbl, lv_color_hex(0x94a3b8), 0);
    lv_obj_set_pos(klbl, 16, 17);

    static const uint32_t kcols[4] = { 0x22c55e, 0x38bdf8, 0xf59e0b, 0xef4444 };
    for (int i = 0; i < 4; i++) {
        g_key_leds[i] = lv_led_create(card_keys);
        lv_obj_set_size(g_key_leds[i], 20, 20);
        lv_obj_set_pos(g_key_leds[i], 195 + i * 140, 16);
        lv_led_set_color(g_key_leds[i], lv_color_hex(kcols[i]));
        lv_led_off(g_key_leds[i]);

        lv_obj_t *kn = lv_label_create(card_keys);
        char kbuf[16];
        snprintf(kbuf, sizeof(kbuf), "BTN K%d", i + 1);
        lv_label_set_text(kn, kbuf);
        lv_obj_set_pos(kn, 224 + i * 140, 17);
    }
}

void lv_screen_lab_tick(mini210s_hw_t *hw, double dt)
{
    int32_t mv = (int32_t)mini210s_hw_read_adc_mv(hw, dt);
    lv_mini_arc_gauge_set_value(&g_arc, mv);
    lv_mini_scope_push(&g_scope, mv);

    mini210s_hw_poll_keys(hw);
    for (int i = 0; i < 4; i++) {
        if (g_key_leds[i]) {
            if (mini210s_hw_get_key(hw, i))
                lv_led_on(g_key_leds[i]);
            else
                lv_led_off(g_key_leds[i]);
        }
    }

    g_cpu_timer += dt;
    if (g_cpu_timer >= 0.5 && g_cpu_bar && g_cpu_lbl) {
        g_cpu_timer = 0.0;
        int pct = (int)(mini210s_hw_read_cpu_pct(hw) + 0.5);
        lv_bar_set_value(g_cpu_bar, pct, LV_ANIM_ON);
        uint32_t col = (pct >= 80) ? 0xef4444 : (pct >= 60) ? 0xf59e0b : 0x22c55e;
        lv_obj_set_style_bg_color(g_cpu_bar, lv_color_hex(col), LV_PART_INDICATOR);
        char cbuf[32];
        snprintf(cbuf, sizeof(cbuf), "Charge CPU : %d%%", pct);
        lv_label_set_text(g_cpu_lbl, cbuf);
    }
}
