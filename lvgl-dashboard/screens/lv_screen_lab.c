#include "lv_screens.h"
#include "../widgets/lv_mini_widgets.h"

#include <stdio.h>

static lv_mini_arc_gauge_t g_arc;
static lv_mini_scope_t     g_scope;
static lv_obj_t           *g_bl_label = NULL;
static mini210s_hw_t      *g_hw = NULL;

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
    lv_obj_set_pos(card_arc, 4, 4);
    lv_obj_set_size(card_arc, 250, 260);
    lv_obj_set_style_bg_color(card_arc, lv_color_hex(0x1c1f29), 0);
    lv_obj_set_style_radius(card_arc, 16, 0);
    lv_obj_set_style_border_width(card_arc, 0, 0);
    g_arc = lv_mini_arc_gauge_create(card_arc, 200, 0, 3300, 0x8b5cf6, "ADC AIN0", "mV");
    lv_obj_center(g_arc.arc);

    /* Top right: Oscilloscope Chart */
    lv_obj_t *card_sc = lv_obj_create(parent);
    lv_obj_set_pos(card_sc, 268, 4);
    lv_obj_set_size(card_sc, 500, 260);
    lv_obj_set_style_bg_color(card_sc, lv_color_hex(0x1c1f29), 0);
    lv_obj_set_style_radius(card_sc, 16, 0);
    lv_obj_set_style_border_width(card_sc, 0, 0);
    lv_obj_t *sc_lbl = lv_label_create(card_sc);
    lv_label_set_text(sc_lbl, "lv_chart — Oscilloscope ADC AIN0 (mV)");
    lv_obj_set_pos(sc_lbl, 6, 0);
    g_scope = lv_mini_scope_create(card_sc, 466, 206, 0, 3300, 0x38bdf8);
    lv_obj_align(g_scope.chart, LV_ALIGN_BOTTOM_MID, 0, 0);

    /* Bottom left: 4 LED Switches */
    lv_obj_t *card_sw = lv_obj_create(parent);
    lv_obj_set_pos(card_sw, 4, 276);
    lv_obj_set_size(card_sw, 376, 118);
    lv_obj_set_style_bg_color(card_sw, lv_color_hex(0x1c1f29), 0);
    lv_obj_set_style_radius(card_sw, 16, 0);
    lv_obj_set_style_border_width(card_sw, 0, 0);

    for (int i = 0; i < 4; i++) {
        lv_obj_t *sw = lv_switch_create(card_sw);
        lv_obj_set_pos(sw, 10 + i * 88, 16);
        lv_obj_set_size(sw, 62, 34);
        if (mini210s_hw_get_led(hw, i))
            lv_obj_add_state(sw, LV_STATE_CHECKED);
        lv_obj_add_event_cb(sw, on_led_switch, LV_EVENT_VALUE_CHANGED, (void *)(intptr_t)i);

        lv_obj_t *lbl = lv_label_create(card_sw);
        char name[16];
        snprintf(name, sizeof(name), "LED %d", i + 1);
        lv_label_set_text(lbl, name);
        lv_obj_set_pos(lbl, 18 + i * 88, 60);
    }

    /* Bottom right: Backlight Slider */
    lv_obj_t *card_sl = lv_obj_create(parent);
    lv_obj_set_pos(card_sl, 394, 276);
    lv_obj_set_size(card_sl, 374, 118);
    lv_obj_set_style_bg_color(card_sl, lv_color_hex(0x1c1f29), 0);
    lv_obj_set_style_radius(card_sl, 16, 0);
    lv_obj_set_style_border_width(card_sl, 0, 0);

    g_bl_label = lv_label_create(card_sl);
    char bbuf[32];
    snprintf(bbuf, sizeof(bbuf), "Luminosite : %d%%", mini210s_hw_get_backlight(hw));
    lv_label_set_text(g_bl_label, bbuf);
    lv_obj_set_pos(g_bl_label, 12, 8);

    lv_obj_t *sl = lv_slider_create(card_sl);
    lv_obj_set_size(sl, 326, 14);
    lv_obj_align(sl, LV_ALIGN_BOTTOM_MID, 0, -18);
    lv_slider_set_range(sl, 0, 100);
    lv_slider_set_value(sl, mini210s_hw_get_backlight(hw), LV_ANIM_OFF);
    lv_obj_add_event_cb(sl, on_bl_slider, LV_EVENT_VALUE_CHANGED, NULL);
}

void lv_screen_lab_tick(mini210s_hw_t *hw, double dt)
{
    int32_t mv = (int32_t)mini210s_hw_read_adc_mv(hw, dt);
    lv_mini_arc_gauge_set_value(&g_arc, mv);
    lv_mini_scope_push(&g_scope, mv);
}
