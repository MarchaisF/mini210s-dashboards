/*
 * Weather Client Public API (Open-Meteo HTTP JSON + Offline Demo Fallback)
 * ========================================================================
 * Defines the data structures shared by the Cairo and LVGL weather screens:
 * current temperature/humidity/wind/WMO code, 24-hour temperature curve,
 * and 4-day min/max forecast.
 */

#ifndef WEATHER_CLIENT_H
#define WEATHER_CLIENT_H

#include <stdbool.h>

typedef enum {
    WEATHER_SUN = 0,
    WEATHER_PARTLY,
    WEATHER_CLOUD,
    WEATHER_RAIN,
    WEATHER_STORM,
    WEATHER_SNOW
} weather_icon_t;

typedef struct {
    char           day_label[16];
    weather_icon_t icon;
    float          temp_min;
    float          temp_max;
    char           desc[24];
} weather_day_t;

typedef struct {
    char           city[48];
    bool           live_data;
    float          temp_c;
    int            humidity_pct;
    float          wind_kmh;
    int            pressure_hpa;
    weather_icon_t icon;
    char           desc[32];
    float          hourly_temp[8];   /* 00h, 03h, 06h, 09h, 12h, 15h, 18h, 21h */
    weather_day_t  forecast[4];
} weather_data_t;

/* Populate realistic demo data immediately (no network required) */
void weather_load_demo(weather_data_t *w, const char *city);

/*
 * Fetch live weather from Open-Meteo (free, no API key) using curl.
 * Falls back cleanly to demo data if offline or curl is unavailable.
 */
bool weather_fetch_open_meteo(weather_data_t *w, const char *city,
                              double lat, double lon);

#endif /* WEATHER_CLIENT_H */
