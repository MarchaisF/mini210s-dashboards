#include "screens.h"
#include "../widgets/ui_bargraph.h"
#include "../widgets/ui_digit.h"
#include "../widgets/ui_gauge.h"
#include "../widgets/ui_scope.h"
#include "../widgets/ui_slider.h"
#include "../widgets/ui_switch.h"

#include <stdio.h>

static ui_gauge_t    g_adc_gauge;
static ui_scope_t    g_scope;
static ui_digit_t    g_volt_digit;
static ui_bargraph_t g_cpu_bar;
static ui_switch_t   g_led_sw[4];
static ui_slider_t   g_bl_slider;
static double        g_cpu_pct = 20.0;
static double        g_cpu_timer = 0.0;

void screen_lab_init(mini210s_hw_t *hw)
{
    ui_gauge_init(&g_adc_gauge, 175, 198, 124, 0.0, 3300.0, 2600.0,
                  "ADC AIN0", "mV", (ui_color_t){ 0.22, 0.74, 0.97, 1.0 });

    ui_scope_init(&g_scope, (ui_rect_t){ 332, 54, 448, 200 }, 0.0, 3300.0,
                  "CH1: AIN0  (mV)", (ui_color_t){ 0.13, 0.77, 0.37, 1.0 });

    g_volt_digit = (ui_digit_t){
        .rect     = { 332, 266, 214, 68 },
        .label    = "TENSION ADC",
        .unit     = "V",
        .fmt      = "%.2f",
        .color    = { 0.96, 0.62, 0.04, 1.0 },
        .warn_val = 2.8,
        .use_warn = true
    };

    g_cpu_bar = (ui_bargraph_t){
        .rect     = { 558, 266, 222, 68 },
        .label    = "CHARGE CPU",
        .min_val  = 0.0,
        .max_val  = 100.0,
        .segments = 16
    };

    static const char *led_names[4] = { "LED 1", "LED 2", "LED 3", "LED 4" };
    for (int i = 0; i < 4; i++) {
        g_led_sw[i] = (ui_switch_t){
            .rect     = { 24 + i * 86, 350, 74, 74 },
            .label    = led_names[i],
            .on_color = { 0.22, 0.74, 0.97, 1.0 },
            .state    = mini210s_hw_get_led(hw, i)
        };
    }

    g_bl_slider = (ui_slider_t){
        .rect    = { 386, 350, 394, 74 },
        .label   = "RETROECLAIRAGE 1-WIRE",
        .unit    = "%",
        .min_val = 0.0,
        .max_val = 100.0,
        .value   = (double)mini210s_hw_get_backlight(hw),
        .accent  = { 0.22, 0.74, 0.97, 1.0 }
    };
}

void screen_lab_update_draw(cairo_t *cr, const ui_input_t *in, mini210s_hw_t *hw, double dt)
{
    double mv = mini210s_hw_read_adc_mv(hw, dt);
    ui_scope_push(&g_scope, mv);

    g_cpu_timer += dt;
    if (g_cpu_timer >= 0.5) {
        g_cpu_pct = mini210s_hw_read_cpu_pct(hw);
        g_cpu_timer = 0.0;
    }

    for (int i = 0; i < 4; i++) {
        if (ui_switch_handle(&g_led_sw[i], in))
            mini210s_hw_set_led(hw, i, g_led_sw[i].state);
    }
    if (ui_slider_handle(&g_bl_slider, in))
        mini210s_hw_set_backlight(hw, (int)(g_bl_slider.value + 0.5));

    /* Background */
    cairo_pattern_t *bg = cairo_pattern_create_linear(0, 42, 0, 480);
    cairo_pattern_add_color_stop_rgb(bg, 0.0, 0.09, 0.12, 0.16);
    cairo_pattern_add_color_stop_rgb(bg, 1.0, 0.05, 0.07, 0.09);
    cairo_set_source(cr, bg);
    cairo_rectangle(cr, 0, 42, 800, 438);
    cairo_fill(cr);
    cairo_pattern_destroy(bg);

    ui_gauge_draw(cr, &g_adc_gauge, mv);
    ui_scope_draw(cr, &g_scope);
    ui_digit_draw(cr, &g_volt_digit, mv / 1000.0);
    ui_bargraph_draw(cr, &g_cpu_bar, g_cpu_pct);
    for (int i = 0; i < 4; i++)
        ui_switch_draw(cr, &g_led_sw[i]);
    ui_slider_draw(cr, &g_bl_slider);
}

void screen_lab_destroy(void)
{
    ui_gauge_destroy(&g_adc_gauge);
}
