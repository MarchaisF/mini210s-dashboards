/*
 * Weather Client Implementation (Open-Meteo API via curl + Demo Dataset)
 * ======================================================================
 * Fetches live forecasts from https://api.open-meteo.com/v1/forecast using
 * popen("curl ...") with lightweight JSON scanning (no external JSON library
 * required), and gracefully falls back to a realistic offline demo dataset
 * when --live-weather is not set or the network is unavailable.
 */

#define _GNU_SOURCE
#include "weather_client.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static weather_icon_t wmo_to_icon(int code)
{
    if (code <= 1) return WEATHER_SUN;
    if (code == 2) return WEATHER_PARTLY;
    if (code <= 48) return WEATHER_CLOUD;
    if (code >= 71 && code <= 77) return WEATHER_SNOW;
    if (code >= 95) return WEATHER_STORM;
    return WEATHER_RAIN;
}

static const char *wmo_to_desc(int code)
{
    if (code == 0) return "Ensoleille";
    if (code <= 2) return "Eclaircies";
    if (code <= 3) return "Nuageux";
    if (code <= 48) return "Brouillard";
    if (code <= 67) return "Averses";
    if (code <= 77) return "Neige";
    if (code <= 82) return "Pluie";
    return "Orage";
}

void weather_load_demo(weather_data_t *w, const char *city)
{
    memset(w, 0, sizeof(*w));
    snprintf(w->city, sizeof(w->city), "%s", (city && city[0]) ? city : "Paris, FR");
    w->live_data    = false;
    w->temp_c       = 14.2f;
    w->humidity_pct = 64;
    w->wind_kmh     = 14.5f;
    w->pressure_hpa = 1018;
    w->icon         = WEATHER_PARTLY;
    snprintf(w->desc, sizeof(w->desc), "Eclaircies");

    static const float demo_hrs[8] = { 8.0f, 7.0f, 9.0f, 12.0f, 14.2f, 15.1f, 13.0f, 10.2f };
    memcpy(w->hourly_temp, demo_hrs, sizeof(demo_hrs));

    const weather_day_t days[4] = {
        { "MERCREDI", WEATHER_SUN,    6.0f, 15.0f, "Ensoleille" },
        { "JEUDI",    WEATHER_PARTLY, 7.0f, 13.0f, "Variable"   },
        { "VENDREDI", WEATHER_RAIN,   5.0f, 10.0f, "Averses"    },
        { "SAMEDI",   WEATHER_CLOUD,  4.0f, 11.0f, "Nuageux"    }
    };
    memcpy(w->forecast, days, sizeof(days));
}

static bool extract_json_float(const char *json, const char *key, float *out)
{
    const char *p = strstr(json, key);
    if (!p) return false;
    p += strlen(key);
    while (*p == ' ' || *p == ':' || *p == '"') p++;
    char *end = NULL;
    float v = strtof(p, &end);
    if (end == p) return false;
    *out = v;
    return true;
}

static int extract_json_float_array(const char *json, const char *key, float *arr, int max_n)
{
    const char *p = strstr(json, key);
    if (!p) return 0;
    p = strchr(p + strlen(key), '[');
    if (!p) return 0;
    p++;
    int count = 0;
    while (*p && *p != ']' && count < max_n) {
        while (*p == ' ' || *p == ',' || *p == '\n') p++;
        if (*p == ']') break;
        char *end = NULL;
        float v = strtof(p, &end);
        if (end == p) break;
        arr[count++] = v;
        p = end;
    }
    return count;
}

bool weather_fetch_open_meteo(weather_data_t *w, const char *city,
                              double lat, double lon)
{
    weather_load_demo(w, city);

    char cmd[512];
    snprintf(cmd, sizeof(cmd),
             "curl -fsS --max-time 4 "
             "\"https://api.open-meteo.com/v1/forecast?"
             "latitude=%.4f&longitude=%.4f"
             "&current=temperature_2m,relative_humidity_2m,wind_speed_10m,surface_pressure,weather_code"
             "&hourly=temperature_2m&forecast_days=5"
             "&daily=weather_code,temperature_2m_max,temperature_2m_min&timezone=auto\" 2>/dev/null",
             lat, lon);

    FILE *fp = popen(cmd, "r");
    if (!fp)
        return false;

    char buf[16384];
    size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
    int rc = pclose(fp);
    if (rc != 0 || n < 32)
        return false;
    buf[n] = '\0';

    const char *cur = strstr(buf, "\"current\"");
    if (!cur)
        return false;

    float temp = w->temp_c, hum = (float)w->humidity_pct, wind = w->wind_kmh;
    float pres = (float)w->pressure_hpa, code = 2.0f;
    if (!extract_json_float(cur, "\"temperature_2m\"", &temp))
        return false;
    extract_json_float(cur, "\"relative_humidity_2m\"", &hum);
    extract_json_float(cur, "\"wind_speed_10m\"", &wind);
    extract_json_float(cur, "\"surface_pressure\"", &pres);
    extract_json_float(cur, "\"weather_code\"", &code);

    w->temp_c       = temp;
    w->humidity_pct = (int)(hum + 0.5f);
    w->wind_kmh     = wind;
    w->pressure_hpa = (int)(pres + 0.5f);
    w->icon         = wmo_to_icon((int)code);
    snprintf(w->desc, sizeof(w->desc), "%s", wmo_to_desc((int)code));

    /* Sample every 3 hours from today's 24h hourly array */
    const char *hr = strstr(buf, "\"hourly\"");
    if (hr) {
        float h24[24];
        int hn = extract_json_float_array(hr, "\"temperature_2m\"", h24, 24);
        if (hn >= 22) {
            for (int i = 0; i < 8; i++)
                w->hourly_temp[i] = h24[i * 3];
        }
    }

    /* Next 4 days forecast */
    const char *daily = strstr(buf, "\"daily\"");
    if (daily) {
        float dcode[5], dmax[5], dmin[5];
        int n1 = extract_json_float_array(daily, "\"weather_code\"", dcode, 5);
        int n2 = extract_json_float_array(daily, "\"temperature_2m_max\"", dmax, 5);
        int n3 = extract_json_float_array(daily, "\"temperature_2m_min\"", dmin, 5);
        static const char *labels[4] = { "J+1", "J+2", "J+3", "J+4" };
        for (int i = 0; i < 4 && (i + 1) < n1 && (i + 1) < n2 && (i + 1) < n3; i++) {
            snprintf(w->forecast[i].day_label, sizeof(w->forecast[i].day_label), "%s", labels[i]);
            w->forecast[i].icon     = wmo_to_icon((int)dcode[i + 1]);
            w->forecast[i].temp_min = dmin[i + 1];
            w->forecast[i].temp_max = dmax[i + 1];
            snprintf(w->forecast[i].desc, sizeof(w->forecast[i].desc), "%s", wmo_to_desc((int)dcode[i + 1]));
        }
    }

    w->live_data = true;
    return true;
}
