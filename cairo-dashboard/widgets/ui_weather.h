/*
 * Cairo Widget — Vector Weather Icons & Forecast Chart (Public API)
 * =================================================================
 * Maps WMO weather codes to procedural vector icons and plots 24h temperature.
 */

#ifndef UI_WEATHER_H
#define UI_WEATHER_H

#include "ui_types.h"
#include "../../common/weather_client.h"

/*
 * Vector weather widgets (Cairo 2D):
 *   - ui_weather_draw_icon()      : vector sun / cloud / rain / storm / snow icon
 *   - ui_weather_draw_curve()     : 24-hour temperature curve card
 *   - ui_weather_draw_day_card()  : individual forecast card
 */

void ui_weather_draw_icon(cairo_t *cr, double cx, double cy, double r, weather_icon_t icon);
void ui_weather_draw_curve(cairo_t *cr, ui_rect_t rect, const float hourly_temp[8]);
void ui_weather_draw_day_card(cairo_t *cr, ui_rect_t rect, const weather_day_t *day);

#endif /* UI_WEATHER_H */
