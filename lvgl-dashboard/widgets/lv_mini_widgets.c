/*
 * LVGL Dashboard — Reusable Custom Widget Helpers (Implementation)
 * ================================================================
 * Implements dark card containers, zero-offset centered lv_scale analog needle
 * dials, and vector weather pictograms without external image assets.
 */

#include "lv_mini_widgets.h"

#include <stdio.h>

lv_mini_needle_gauge_t lv_mini_needle_gauge_create(lv_obj_t *parent, int32_t size,
                                                   int32_t min_v, int32_t max_v,
                                                   int32_t red_start,
                                                   const char *title, const char *unit)
{
    lv_mini_needle_gauge_t g = {0};
    g.unit       = unit ? unit : "";
    g.needle_len = (size / 2) - 34;

    /* Outer circular metallic bezel container so g.scale has pad=0, border=0
     * and lv_scale_set_line_needle_value() pivots at the exact dial center. */
    lv_obj_t *bezel = lv_obj_create(parent);
    lv_obj_set_size(bezel, size, size);
    lv_obj_set_style_bg_opa(bezel, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(bezel, lv_color_hex(0x141822), 0);
    lv_obj_set_style_radius(bezel, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(bezel, 5, 0);
    lv_obj_set_style_border_color(bezel, lv_color_hex(0x475569), 0);
    lv_obj_set_style_pad_all(bezel, 0, 0);
    lv_obj_remove_flag(bezel, LV_OBJ_FLAG_SCROLLABLE);

    int32_t inner = size - 22;
    g.scale = lv_scale_create(bezel);
    lv_obj_set_size(g.scale, inner, inner);
    lv_obj_center(g.scale);
    lv_scale_set_mode(g.scale, LV_SCALE_MODE_ROUND_INNER);
    lv_scale_set_range(g.scale, min_v, max_v);
    lv_scale_set_angle_range(g.scale, 270);
    lv_scale_set_rotation(g.scale, 135);
    lv_scale_set_total_tick_count(g.scale, 41);
    lv_scale_set_major_tick_every(g.scale, 5);
    lv_scale_set_label_show(g.scale, true);

    lv_obj_set_style_bg_opa(g.scale, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(g.scale, 0, 0);
    lv_obj_set_style_pad_all(g.scale, 0, 0);
    lv_obj_set_style_length(g.scale, 10, LV_PART_INDICATOR);
    lv_obj_set_style_length(g.scale, 5, LV_PART_ITEMS);
    lv_obj_set_style_line_color(g.scale, lv_color_hex(0xe2e8f0), LV_PART_INDICATOR);
    lv_obj_set_style_line_color(g.scale, lv_color_hex(0x64748b), LV_PART_ITEMS);
    lv_obj_set_style_text_color(g.scale, lv_color_hex(0xcbd5e1), LV_PART_INDICATOR);

    /* Redline warning section */
    if (red_start < max_v) {
        static lv_style_t red_style;
        static bool red_init = false;
        if (!red_init) {
            lv_style_init(&red_style);
            lv_style_set_arc_color(&red_style, lv_color_hex(0xef4444));
            lv_style_set_arc_width(&red_style, 6);
            lv_style_set_line_color(&red_style, lv_color_hex(0xef4444));
            lv_style_set_text_color(&red_style, lv_color_hex(0xf87171));
            red_init = true;
        }
        lv_scale_section_t *sec = lv_scale_add_section(g.scale);
        lv_scale_section_set_range(sec, red_start, max_v);
        lv_scale_section_set_style(sec, LV_PART_MAIN, &red_style);
        lv_scale_section_set_style(sec, LV_PART_INDICATOR, &red_style);
        lv_scale_section_set_style(sec, LV_PART_ITEMS, &red_style);
    }

    /* Title label */
    lv_obj_t *lbl_title = lv_label_create(bezel);
    lv_label_set_text(lbl_title, title ? title : "");
    lv_obj_set_style_text_color(lbl_title, lv_color_hex(0x94a3b8), 0);
    lv_obj_align(lbl_title, LV_ALIGN_CENTER, 0, -size / 5);

    /* Digital readout at bottom of dial */
    g.value_label = lv_label_create(bezel);
    lv_obj_set_style_text_font(g.value_label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(g.value_label, lv_color_hex(0x38bdf8), 0);
    lv_obj_align(g.value_label, LV_ALIGN_CENTER, 0, size / 4);

    /* Animated line needle (child of g.scale with 0 pad/border -> exact center pivot) */
    g.needle = lv_line_create(g.scale);
    lv_obj_set_style_line_width(g.needle, 5, LV_PART_MAIN);
    lv_obj_set_style_line_rounded(g.needle, true, LV_PART_MAIN);
    lv_obj_set_style_line_color(g.needle, lv_color_hex(0xff3b30), LV_PART_MAIN);

    /* Center hub cap */
    lv_obj_t *hub = lv_obj_create(bezel);
    lv_obj_set_size(hub, 20, 20);
    lv_obj_set_style_radius(hub, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(hub, lv_color_hex(0x94a3b8), 0);
    lv_obj_set_style_border_width(hub, 2, 0);
    lv_obj_set_style_border_color(hub, lv_color_hex(0x0f172a), 0);
    lv_obj_center(hub);

    lv_obj_update_layout(bezel);
    lv_mini_needle_gauge_set_value(&g, min_v);
    g.scale = bezel; /* Expose outer bezel for caller alignment, keep scale via needle parent */
    return g;
}

void lv_mini_needle_gauge_set_value(lv_mini_needle_gauge_t *g, int32_t value)
{
    lv_obj_t *real_scale = lv_obj_get_parent(g->needle);
    lv_scale_set_line_needle_value(real_scale, g->needle, g->needle_len, value);
    char buf[32];
    snprintf(buf, sizeof(buf), "%d %s", (int)value, g->unit);
    lv_label_set_text(g->value_label, buf);
}

lv_mini_arc_gauge_t lv_mini_arc_gauge_create(lv_obj_t *parent, int32_t size,
                                             int32_t min_v, int32_t max_v,
                                             uint32_t color_hex,
                                             const char *title, const char *unit)
{
    lv_mini_arc_gauge_t g = {0};
    g.unit = unit ? unit : "";

    g.arc = lv_arc_create(parent);
    lv_obj_set_size(g.arc, size, size);
    lv_arc_set_rotation(g.arc, 135);
    lv_arc_set_bg_angles(g.arc, 0, 270);
    lv_arc_set_range(g.arc, min_v, max_v);
    lv_obj_remove_style(g.arc, NULL, LV_PART_KNOB);
    lv_obj_remove_flag(g.arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_arc_width(g.arc, 14, LV_PART_MAIN);
    lv_obj_set_style_arc_width(g.arc, 14, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(g.arc, lv_color_hex(0x2d3242), LV_PART_MAIN);
    lv_obj_set_style_arc_color(g.arc, lv_color_hex(color_hex), LV_PART_INDICATOR);

    g.value_label = lv_label_create(g.arc);
    lv_obj_set_style_text_font(g.value_label, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(g.value_label, lv_color_hex(0xffffff), 0);
    lv_obj_align(g.value_label, LV_ALIGN_CENTER, 0, -6);

    lv_obj_t *lbl = lv_label_create(g.arc);
    lv_label_set_text(lbl, title ? title : "");
    lv_obj_set_style_text_color(lbl, lv_color_hex(0x9ca3af), 0);
    lv_obj_align(lbl, LV_ALIGN_CENTER, 0, 28);

    lv_mini_arc_gauge_set_value(&g, min_v);
    return g;
}

void lv_mini_arc_gauge_set_value(lv_mini_arc_gauge_t *g, int32_t value)
{
    lv_arc_set_value(g->arc, value);
    char buf[32];
    snprintf(buf, sizeof(buf), "%d%s", (int)value, g->unit);
    lv_label_set_text(g->value_label, buf);
}

lv_mini_scope_t lv_mini_scope_create(lv_obj_t *parent, int32_t w, int32_t h,
                                     int32_t min_y, int32_t max_y, uint32_t color_hex)
{
    lv_mini_scope_t s = {0};
    s.chart = lv_chart_create(parent);
    lv_obj_set_size(s.chart, w, h);
    lv_chart_set_type(s.chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(s.chart, 100);
    lv_chart_set_range(s.chart, LV_CHART_AXIS_PRIMARY_Y, min_y, max_y);
    lv_chart_set_div_line_count(s.chart, 5, 8);
    lv_obj_set_style_size(s.chart, 0, 0, LV_PART_INDICATOR); /* hide point dots */
    lv_obj_set_style_line_width(s.chart, 3, LV_PART_ITEMS);
    lv_obj_set_style_bg_color(s.chart, lv_color_hex(0x11151d), 0);
    lv_obj_set_style_border_color(s.chart, lv_color_hex(0x2d3548), 0);
    s.series = lv_chart_add_series(s.chart, lv_color_hex(color_hex), LV_CHART_AXIS_PRIMARY_Y);
    return s;
}

void lv_mini_scope_push(lv_mini_scope_t *s, int32_t sample)
{
    lv_chart_set_next_value(s->chart, s->series, sample);
}
