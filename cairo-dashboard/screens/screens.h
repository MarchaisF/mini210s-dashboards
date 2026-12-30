/*
 * Cairo Dashboard — Screen Lifecycle Declarations
 * ===============================================
 * Declares init/update_draw/destroy entry points for the 3 dashboard screens:
 *   - screen_lab     : Lab instruments, oscilloscope, LEDs, K1..K4, backlight
 *   - screen_auto    : Automotive dual needle cluster (RPM + Speed)
 *   - screen_weather : Weather station (current + 24h curve + 4-day forecast)
 */

#ifndef CAIRO_SCREENS_H
#define CAIRO_SCREENS_H

#include "../backend/display.h"
#include "../../common/mini210s_hw.h"
#include "../../common/weather_client.h"

void screen_lab_init(mini210s_hw_t *hw);
void screen_lab_update_draw(cairo_t *cr, const ui_input_t *in, mini210s_hw_t *hw, double dt);
void screen_lab_destroy(void);

void screen_auto_init(void);
void screen_auto_update_draw(cairo_t *cr, const ui_input_t *in, mini210s_hw_t *hw, double dt);
void screen_auto_destroy(void);

void screen_weather_init(const weather_data_t *w);
void screen_weather_update_draw(cairo_t *cr, const ui_input_t *in, weather_data_t *w, double dt);

#endif /* CAIRO_SCREENS_H */
