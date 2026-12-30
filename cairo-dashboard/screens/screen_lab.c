/*
 * Cairo Dashboard — Screen 1: Lab & Oscilloscope
 * ==============================================
 * Combines an analog 0..3.5 V gauge (AIN0 potentiometer), a phosphor-style
 * rolling oscilloscope with Y-axis scale, an OLED numeric readout, a CPU load
 * bargraph, 4 interactive LED1..LED4 switches, 4 K1..K4 push-button status
 * indicators, and a 1-wire LCD backlight brightness slider.
 */

#include "screens.h"
#include "../widgets/ui_bargraph.h"
#include "../widgets/ui_digit.h"
#include "../widgets/ui_gauge.h"
#include "../widgets/ui_led.h"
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
static ui_led_t      g_key_led[4];
static double        g_cpu_pct = 20.0;
static double        g_cpu_timer = 0.0;

void screen_lab_init(mini210s_hw_t *hw)
{
    ui_gauge_init(&g_adc_gauge, 175, 192, 120, 0.0, 3500.0, 2800.0,
                  "ADC AIN0 (V)", "mV", (ui_color_t){ 0.22, 0.74, 0.97, 1.0 });
    g_adc_gauge.major_ticks   = 7;      /* 0.0, 0.5, 1.0, 1.5, 2.0, 2.5, 3.0, 3.5 V */
    g_adc_gauge.label_divisor = 1000.0;
    g_adc_gauge.tick_fmt      = "%.1f";

    ui_scope_init(&g_scope, (ui_rect_t){ 332, 52, 448, 196 }, 0.0, 3300.0,
                  "CH1: AIN0  550mV/div", (ui_color_t){ 0.13, 0.77, 0.37, 1.0 });

    g_volt_digit = (ui_digit_t){
        .rect     = { 332, 258, 214, 68 },
        .label    = "TENSION ADC",
        .unit     = "V",
        .fmt      = "%.2f",
        .color    = { 0.96, 0.62, 0.04, 1.0 },
        .warn_val = 2.8,
        .use_warn = true
    };

    g_cpu_bar = (ui_bargraph_t){
        .rect     = { 558, 258, 222, 68 },
        .label    = "CHARGE CPU",
        .min_val  = 0.0,
        .max_val  = 100.0,
        .segments = 16
    };

    static const char *led_names[4] = { "LED 1", "LED 2", "LED 3", "LED 4" };
    for (int i = 0; i < 4; i++) {
        g_led_sw[i] = (ui_switch_t){
            .rect     = { 24 + i * 86, 338, 74, 72 },
            .label    = led_names[i],
            .on_color = { 0.22, 0.74, 0.97, 1.0 },
            .state    = mini210s_hw_get_led(hw, i)
        };
    }

    g_bl_slider = (ui_slider_t){
        .rect    = { 386, 338, 394, 72 },
        .label   = "RETROECLAIRAGE 1-WIRE",
        .unit    = "%",
        .min_val = 0.0,
        .max_val = 100.0,
        .value   = (double)mini210s_hw_get_backlight(hw),
        .accent  = { 0.22, 0.74, 0.97, 1.0 }
    };

    static const char *key_names[4] = { "BTN K1", "BTN K2", "BTN K3", "BTN K4" };
    static const ui_color_t key_cols[4] = {
        { 0.13, 0.77, 0.37, 1.0 },
        { 0.22, 0.74, 0.97, 1.0 },
        { 0.96, 0.62, 0.04, 1.0 },
        { 0.94, 0.27, 0.27, 1.0 }
    };
    for (int i = 0; i < 4; i++) {
        g_key_led[i] = (ui_led_t){
            .cx     = 225 + i * 145,
            .cy     = 446,
            .radius = 10.0,
            .label  = key_names[i],
            .color  = key_cols[i]
        };
    }
}

void screen_lab_update_draw(cairo_t *cr, const ui_input_t *in, mini210s_hw_t *hw, double dt)
{
    double mv = mini210s_hw_read_adc_mv(hw, dt);
    ui_scope_push(&g_scope, mv);
    mini210s_hw_poll_keys(hw);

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

    /* Solid dark background (avoids per-frame full-screen software gradient on ARM) */
    cairo_set_source_rgb(cr, 0.07, 0.09, 0.13);
    cairo_rectangle(cr, 0, 42, 800, 438);
    cairo_fill(cr);

    ui_gauge_draw(cr, &g_adc_gauge, mv);
    ui_scope_draw(cr, &g_scope);
    ui_digit_draw(cr, &g_volt_digit, mv / 1000.0);
    ui_bargraph_draw(cr, &g_cpu_bar, g_cpu_pct);
    for (int i = 0; i < 4; i++)
        ui_switch_draw(cr, &g_led_sw[i]);
    ui_slider_draw(cr, &g_bl_slider);

    /* Bottom physical board buttons indicator bar (K1..K4 -> gpio-keys) */
    ui_rounded_rect(cr, 24, 422, 756, 46, 10.0);
    cairo_set_source_rgb(cr, 0.04, 0.06, 0.09);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.17, 0.21, 0.27);
    cairo_set_line_width(cr, 1.2);
    cairo_stroke(cr);

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 11.5);
    cairo_set_source_rgb(cr, 0.58, 0.64, 0.72);
    cairo_move_to(cr, 40, 450);
    cairo_show_text(cr, "BOUTONS CARTE :");

    for (int i = 0; i < 4; i++)
        ui_led_draw(cr, &g_key_led[i], mini210s_hw_get_key(hw, i));
}

void screen_lab_destroy(void)
{
    ui_gauge_destroy(&g_adc_gauge);
}
