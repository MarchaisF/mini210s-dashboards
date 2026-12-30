/*
 * LVGL Dashboard — Tab 2: Automotive Cluster (lv_scale Needle Gauges)
 * ===================================================================
 * Uses LVGL 9's lv_scale widget inside zero-padding circular bezel containers
 * to render accurately centered analog RPM (0..8000) and Speed (0..240) needles.
 */

#include "lv_screens.h"
#include "../widgets/lv_mini_widgets.h"

#include <math.h>
#include <stdio.h>

/*
 * Automotive Cluster built with LVGL 9 real needle gauges (lv_scale + lv_line).
 */

static lv_mini_needle_gauge_t g_rpm;
static lv_mini_needle_gauge_t g_speed;
static lv_obj_t              *g_gear_lbl = NULL;
static double                 g_t = 0.0;

void lv_screen_auto_create(lv_obj_t *parent)
{
    lv_obj_set_style_pad_all(parent, 8, 0);
    lv_obj_set_style_bg_color(parent, lv_color_hex(0x0d1117), 0);

    /* Left: RPM Tachometer with real animated needle */
    g_rpm = lv_mini_needle_gauge_create(parent, 290, 0, 8000, 6200, "RPM", "tr/m");
    lv_obj_align(g_rpm.scale, LV_ALIGN_LEFT_MID, 14, 0);

    /* Right: Speedometer with real animated needle */
    g_speed = lv_mini_needle_gauge_create(parent, 290, 0, 240, 180, "VITESSE", "km/h");
    lv_obj_align(g_speed.scale, LV_ALIGN_RIGHT_MID, -14, 0);

    /* Center gear & trip computer card */
    lv_obj_t *mid = lv_obj_create(parent);
    lv_obj_set_size(mid, 128, 240);
    lv_obj_align(mid, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_bg_color(mid, lv_color_hex(0x161b26), 0);
    lv_obj_set_style_radius(mid, 14, 0);
    lv_obj_set_style_border_color(mid, lv_color_hex(0x334155), 0);

    lv_obj_t *t1 = lv_label_create(mid);
    lv_label_set_text(t1, "RAPPORT");
    lv_obj_set_style_text_color(t1, lv_color_hex(0x94a3b8), 0);
    lv_obj_align(t1, LV_ALIGN_TOP_MID, 0, 6);

    g_gear_lbl = lv_label_create(mid);
    lv_label_set_text(g_gear_lbl, "3");
    lv_obj_set_style_text_font(g_gear_lbl, &lv_font_montserrat_40, 0);
    lv_obj_set_style_text_color(g_gear_lbl, lv_color_hex(0x22c55e), 0);
    lv_obj_align(g_gear_lbl, LV_ALIGN_TOP_MID, 0, 38);

    lv_obj_t *odo = lv_label_create(mid);
    lv_label_set_text(odo, "CONSO\n6.4 L/100\n\nTOTAL\n42 819 km");
    lv_obj_set_style_text_align(odo, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(odo, lv_color_hex(0x38bdf8), 0);
    lv_obj_align(odo, LV_ALIGN_BOTTOM_MID, 0, -10);
}

void lv_screen_auto_tick(mini210s_hw_t *hw, double dt)
{
    g_t += dt;
    double speed, rpm;
    if (!hw->sim_mode && hw->has_adc) {
        double throttle = mini210s_hw_read_adc_raw(hw, dt) / 4095.0;
        speed = throttle * 220.0;
        rpm   = 900.0 + throttle * 6600.0;
    } else {
        speed = 92.0 + sin(g_t * 0.7) * 58.0 + sin(g_t * 1.9) * 14.0;
        rpm   = 1400.0 + (speed / 165.0) * 5400.0 + sin(g_t * 3.1) * 180.0;
    }

    lv_mini_needle_gauge_set_value(&g_rpm, (int32_t)rpm);
    lv_mini_needle_gauge_set_value(&g_speed, (int32_t)speed);

    const char *gear = (speed < 25) ? "1" : (speed < 50) ? "2" :
                       (speed < 80) ? "3" : (speed < 115) ? "4" : "5";
    lv_label_set_text(g_gear_lbl, gear);
}
