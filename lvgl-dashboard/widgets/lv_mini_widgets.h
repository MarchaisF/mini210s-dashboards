/*
 * LVGL Dashboard — Reusable Custom Widget Helpers (Public API)
 * ============================================================
 * Helper constructors for styled cards, circular needle gauges (lv_scale),
 * and procedural vector weather icons built on top of LVGL 9 primitives.
 */

#ifndef LV_MINI_WIDGETS_H
#define LV_MINI_WIDGETS_H

#include "lvgl.h"

/*
 * Reusable LVGL 9.2 widget wrappers for Mini210s dashboards.
 * Each helper returns a clean struct that can be dropped into any LVGL screen.
 */

/* 1. Real analog needle gauge built on LVGL 9 lv_scale + lv_line needle */
typedef struct {
    lv_obj_t *scale;
    lv_obj_t *needle;
    lv_obj_t *value_label;
    int32_t   needle_len;
    const char *unit;
} lv_mini_needle_gauge_t;

lv_mini_needle_gauge_t lv_mini_needle_gauge_create(lv_obj_t *parent, int32_t size,
                                                   int32_t min_v, int32_t max_v,
                                                   int32_t red_start,
                                                   const char *title, const char *unit);
void lv_mini_needle_gauge_set_value(lv_mini_needle_gauge_t *g, int32_t value);

/* 2. Modern flat arc gauge (lv_arc) */
typedef struct {
    lv_obj_t *arc;
    lv_obj_t *value_label;
    const char *unit;
} lv_mini_arc_gauge_t;

lv_mini_arc_gauge_t lv_mini_arc_gauge_create(lv_obj_t *parent, int32_t size,
                                             int32_t min_v, int32_t max_v,
                                             uint32_t color_hex,
                                             const char *title, const char *unit);
void lv_mini_arc_gauge_set_value(lv_mini_arc_gauge_t *g, int32_t value);

/* 3. Real-time oscilloscope chart (lv_chart) */
typedef struct {
    lv_obj_t        *chart;
    lv_chart_series_t *series;
} lv_mini_scope_t;

lv_mini_scope_t lv_mini_scope_create(lv_obj_t *parent, int32_t w, int32_t h,
                                     int32_t min_y, int32_t max_y, uint32_t color_hex);
void lv_mini_scope_push(lv_mini_scope_t *s, int32_t sample);

#endif /* LV_MINI_WIDGETS_H */
