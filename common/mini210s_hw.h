/*
 * FriendlyARM Mini210s — Shared Hardware Abstraction Layer (Public API)
 * =====================================================================
 * Provides a unified interface for both the Cairo and LVGL dashboards to
 * access Mini210s Linux sysfs/evdev peripherals (ADC AIN0 potentiometer,
 * 4 user LEDs, 4 GPIO push-buttons K1..K4, 1-wire LCD backlight, /proc/stat
 * CPU load, and Goodix GT801 touchscreen auto-detection) with transparent
 * automatic fallback to simulation mode when running on a PC.
 */

#ifndef MINI210S_HW_H
#define MINI210S_HW_H

#include <stdbool.h>
#include <stdint.h>

/*
 * Shared Mini210s hardware abstraction layer.
 * Uses real Linux sysfs/evdev interfaces when running on the Mini210s
 * (ADC AIN0, 4 LEDs on GPJ2_0..3, 1-wire backlight, CPU usage), and
 * seamlessly falls back to simulated values on a PC or when unavailable.
 */

typedef struct {
    bool has_adc;
    bool has_leds;
    bool has_backlight;
    bool sim_mode;
    bool led_state[4];
    bool key_state[4];  /* Physical board buttons K1..K4 (gpio-keys) */
    int  keys_fd;
    int  backlight_pct;
    /* CPU load tracking */
    uint64_t prev_idle;
    uint64_t prev_total;
    double   sim_time;
} mini210s_hw_t;

void   mini210s_hw_init(mini210s_hw_t *hw);
void   mini210s_hw_set_sim(mini210s_hw_t *hw, bool sim);

/* Poll physical board buttons K1..K4 (gpio-keys) */
void   mini210s_hw_poll_keys(mini210s_hw_t *hw);
bool   mini210s_hw_get_key(const mini210s_hw_t *hw, int index);

/* Returns raw ADC value [0..4095] (or simulated waveform in sim mode) */
int    mini210s_hw_read_adc_raw(mini210s_hw_t *hw, double dt);
/* Returns ADC voltage in millivolts [0..3300] */
double mini210s_hw_read_adc_mv(mini210s_hw_t *hw, double dt);

/* Control Mini210s LEDs (index 0..3 -> mini210s:led1..led4) */
void   mini210s_hw_set_led(mini210s_hw_t *hw, int index, bool on);
bool   mini210s_hw_get_led(const mini210s_hw_t *hw, int index);

/* Control 1-wire backlight brightness [0..100]% */
void   mini210s_hw_set_backlight(mini210s_hw_t *hw, int pct);
int    mini210s_hw_get_backlight(const mini210s_hw_t *hw);

/* Returns CPU utilization [0.0..100.0]% from /proc/stat */
double mini210s_hw_read_cpu_pct(mini210s_hw_t *hw);

/* Auto-detect Goodix GT801 touchscreen event device (e.g. /dev/input/event2) */
int    mini210s_hw_find_touch_dev(char *out_path, int out_len);

#endif /* MINI210S_HW_H */
