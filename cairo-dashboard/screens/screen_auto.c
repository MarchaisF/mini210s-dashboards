/*
 * Cairo Dashboard — Screen 2: Automotive Instrument Cluster
 * =========================================================
 * Renders dual brushed-metal analog gauges (RPM 0..8000 with redline and
 * Speed 0..240 km/h), gear indicator, trip computer, and coolant/fuel bars.
 * In Hardware mode on Mini210s, the onboard AIN0 potentiometer acts as throttle.
 */

#include "screens.h"
#include "../widgets/ui_gauge.h"

#include <math.h>
#include <stdio.h>

static ui_gauge_t g_rpm_gauge;
static ui_gauge_t g_spd_gauge;
static double     g_sim_t = 0.0;

void screen_auto_init(void)
{
    ui_gauge_init(&g_rpm_gauge, 195, 250, 154, 0.0, 8000.0, 6200.0,
                  "RPM x1000", "tr/m", (ui_color_t){ 0.96, 0.62, 0.04, 1.0 });
    g_rpm_gauge.label_divisor = 1000.0;

    ui_gauge_init(&g_spd_gauge, 605, 250, 154, 0.0, 240.0, 180.0,
                  "VITESSE", "km/h", (ui_color_t){ 0.22, 0.74, 0.97, 1.0 });
    g_spd_gauge.label_divisor = 1.0;
}

static void draw_mini_bar(cairo_t *cr, double x, double y, double w,
                          const char *label, double frac, ui_color_t col)
{
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 11.0);
    cairo_set_source_rgb(cr, 0.58, 0.64, 0.72);
    cairo_move_to(cr, x, y - 6.0);
    cairo_show_text(cr, label);

    ui_rounded_rect(cr, x, y, w, 12.0, 6.0);
    cairo_set_source_rgb(cr, 0.07, 0.09, 0.14);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.20, 0.25, 0.33);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);

    if (frac < 0.0) frac = 0.0;
    if (frac > 1.0) frac = 1.0;
    ui_rounded_rect(cr, x + 2.0, y + 2.0, (w - 4.0) * frac, 8.0, 4.0);
    ui_set_color(cr, col);
    cairo_fill(cr);
}

void screen_auto_update_draw(cairo_t *cr, const ui_input_t *in, mini210s_hw_t *hw, double dt)
{
    (void)in;
    g_sim_t += dt;

    double speed, rpm;
    if (!hw->sim_mode && hw->has_adc) {
        /* Potentiometer acts as throttle pedal! */
        double throttle = mini210s_hw_read_adc_raw(hw, dt) / 4095.0;
        speed = throttle * 220.0;
        rpm   = 900.0 + throttle * 6600.0;
    } else {
        speed = 92.0 + sin(g_sim_t * 0.7) * 58.0 + sin(g_sim_t * 1.9) * 14.0;
        rpm   = 1400.0 + (speed / 165.0) * 5400.0 + sin(g_sim_t * 3.1) * 180.0;
    }

    /* Deep radial automotive background */
    cairo_pattern_t *bg = cairo_pattern_create_radial(400, 250, 60, 400, 250, 440);
    cairo_pattern_add_color_stop_rgb(bg, 0.0, 0.09, 0.13, 0.19);
    cairo_pattern_add_color_stop_rgb(bg, 1.0, 0.03, 0.04, 0.05);
    cairo_set_source(cr, bg);
    cairo_rectangle(cr, 0, 42, 800, 438);
    cairo_fill(cr);
    cairo_pattern_destroy(bg);

    ui_gauge_draw(cr, &g_rpm_gauge, rpm);
    ui_gauge_draw(cr, &g_spd_gauge, speed);

    /* Center OLED Trip Computer */
    ui_rounded_rect(cr, 354, 128, 92, 238, 12.0);
    cairo_set_source_rgb(cr, 0.04, 0.06, 0.09);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.20, 0.25, 0.33);
    cairo_set_line_width(cr, 1.5);
    cairo_stroke(cr);

    cairo_set_source_rgb(cr, 0.45, 0.52, 0.62);
    ui_draw_text_centered(cr, 400, 150, "RAPPORT", 11.0, true);

    const char *gear = (speed < 25) ? "1" : (speed < 50) ? "2" :
                       (speed < 80) ? "3" : (speed < 115) ? "4" : "5";
    cairo_set_source_rgb(cr, 0.13, 0.77, 0.37);
    ui_draw_text_centered(cr, 400, 198, gear, 50.0, true);

    cairo_set_source_rgb(cr, 0.45, 0.52, 0.62);
    ui_draw_text_centered(cr, 400, 240, "CONSO", 11.0, true);
    cairo_set_source_rgb(cr, 0.89, 0.91, 0.94);
    ui_draw_text_centered(cr, 400, 260, "6.4 L/100", 14.0, true);

    cairo_set_source_rgb(cr, 0.45, 0.52, 0.62);
    ui_draw_text_centered(cr, 400, 294, "TOTAL", 11.0, true);
    cairo_set_source_rgb(cr, 0.22, 0.74, 0.97);
    ui_draw_text_centered(cr, 400, 314, "042 819 km", 13.0, true);

    cairo_set_source_rgb(cr, 0.58, 0.64, 0.72);
    ui_draw_text_centered(cr, 400, 344, "EXT 18.5°C", 11.5, true);

    /* Coolant & Fuel bars */
    draw_mini_bar(cr, 95,  444, 220, "TEMP. EAU  89°C", 0.52, (ui_color_t){ 0.22, 0.74, 0.97, 1.0 });
    draw_mini_bar(cr, 485, 444, 220, "CARBURANT  68%",  0.68, (ui_color_t){ 0.96, 0.62, 0.04, 1.0 });
}

void screen_auto_destroy(void)
{
    ui_gauge_destroy(&g_rpm_gauge);
    ui_gauge_destroy(&g_spd_gauge);
}
