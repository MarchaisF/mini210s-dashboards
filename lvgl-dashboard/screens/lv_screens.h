/*
 * LVGL Dashboard — Screen Builders & Periodic Update Callbacks
 * ============================================================
 * Declares create() and tick() entry points for the 3 LVGL 9.2 dashboard tabs.
 */

#ifndef LV_SCREENS_H
#define LV_SCREENS_H

#include "lvgl.h"
#include "../../common/mini210s_hw.h"
#include "../../common/weather_client.h"

void lv_screen_lab_create(lv_obj_t *parent, mini210s_hw_t *hw);
void lv_screen_lab_tick(mini210s_hw_t *hw, double dt);

void lv_screen_auto_create(lv_obj_t *parent);
void lv_screen_auto_tick(mini210s_hw_t *hw, double dt);

void lv_screen_weather_create(lv_obj_t *parent, const weather_data_t *w);

#endif /* LV_SCREENS_H */
