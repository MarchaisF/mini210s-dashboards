/*
 * FriendlyARM Mini210s — Shared Hardware Abstraction Layer (Implementation)
 * =========================================================================
 * Probes Linux sysfs and evdev interfaces at startup:
 *   - ADC AIN0   : /sys/bus/iio/devices/iio:device0/in_voltage0_raw (0..4095 -> 0..3.3 V)
 *   - LEDs       : /sys/class/leds/led1..led4/brightness
 *   - Backlight  : /sys/class/backlight/mini210s-1wire-backlight/brightness (0..127)
 *   - Buttons    : /dev/input/event* matching "gpio-keys" (KEY_1..KEY_4 -> K1..K4)
 *   - Touch      : /dev/input/event* matching "Goodix" capacitive controller (i2c-2 @ 0x55)
 *   - CPU Load   : /proc/stat delta jiffies (total vs idle+iowait)
 * When hardware nodes are absent (e.g. desktop PC preview), sim_mode is enabled.
 */

#define _GNU_SOURCE
#include "mini210s_hw.h"

#include <fcntl.h>
#include <linux/input.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#define ADC_SYSFS_PATH "/sys/bus/iio/devices/iio:device0/in_voltage0_raw"
#define BL_SYSFS_PATH  "/sys/class/backlight/friendlyarm-1wire/brightness"

static void write_sysfs_str(const char *path, const char *val)
{
    int fd = open(path, O_WRONLY);
    if (fd >= 0) {
        ssize_t r = write(fd, val, strlen(val));
        (void)r;
        close(fd);
    }
}

void mini210s_hw_init(mini210s_hw_t *hw)
{
    memset(hw, 0, sizeof(*hw));
    hw->keys_fd       = -1;
    hw->has_adc       = (access(ADC_SYSFS_PATH, R_OK) == 0);
    hw->has_leds      = (access("/sys/class/leds/mini210s:led1/brightness", W_OK) == 0);
    hw->has_backlight = (access(BL_SYSFS_PATH, W_OK) == 0);
    hw->sim_mode      = !hw->has_adc;
    hw->backlight_pct = 80;

    /* Auto-detect physical board buttons (gpio-keys: K1..K4 -> KEY_1..KEY_4) */
    for (int i = 0; i < 12; i++) {
        char dev[32], name[128] = {0};
        snprintf(dev, sizeof(dev), "/dev/input/event%d", i);
        int fd = open(dev, O_RDONLY | O_NONBLOCK);
        if (fd < 0) continue;
        ioctl(fd, EVIOCGNAME(sizeof(name) - 1), name);
        if (strstr(name, "gpio-keys")) {
            hw->keys_fd = fd;
            break;
        }
        close(fd);
    }

    if (hw->has_leds) {
        for (int i = 0; i < 4; i++) {
            mini210s_hw_set_led(hw, i, false);
        }
    } else {
        hw->led_state[0] = true;
        hw->led_state[2] = true;
    }
}

void mini210s_hw_poll_keys(mini210s_hw_t *hw)
{
    if (hw->keys_fd < 0)
        return;
    struct input_event ev;
    while (read(hw->keys_fd, &ev, sizeof(ev)) == (ssize_t)sizeof(ev)) {
        if (ev.type == EV_KEY) {
            if (ev.code == KEY_1) hw->key_state[0] = (ev.value != 0);
            else if (ev.code == KEY_2) hw->key_state[1] = (ev.value != 0);
            else if (ev.code == KEY_3) hw->key_state[2] = (ev.value != 0);
            else if (ev.code == KEY_4) hw->key_state[3] = (ev.value != 0);
        }
    }
}

bool mini210s_hw_get_key(const mini210s_hw_t *hw, int index)
{
    if (index < 0 || index >= 4)
        return false;
    return hw->key_state[index];
}

void mini210s_hw_set_sim(mini210s_hw_t *hw, bool sim)
{
    hw->sim_mode = sim;
}

int mini210s_hw_read_adc_raw(mini210s_hw_t *hw, double dt)
{
    hw->sim_time += dt;
    if (!hw->sim_mode && hw->has_adc) {
        FILE *f = fopen(ADC_SYSFS_PATH, "r");
        if (f) {
            int val = 0;
            if (fscanf(f, "%d", &val) == 1) {
                fclose(f);
                if (val < 0) val = 0;
                if (val > 4095) val = 4095;
                return val;
            }
            fclose(f);
        }
    }
    /* Smooth multi-harmonic demo waveform */
    double s = 0.50 + 0.34 * sin(hw->sim_time * 1.8) + 0.12 * sin(hw->sim_time * 5.3);
    int v = (int)(s * 4095.0);
    if (v < 0) v = 0;
    if (v > 4095) v = 4095;
    return v;
}

double mini210s_hw_read_adc_mv(mini210s_hw_t *hw, double dt)
{
    return (double)mini210s_hw_read_adc_raw(hw, dt) * 3300.0 / 4095.0;
}

void mini210s_hw_set_led(mini210s_hw_t *hw, int index, bool on)
{
    if (index < 0 || index >= 4)
        return;
    hw->led_state[index] = on;
    if (hw->has_leds) {
        char path[96];
        snprintf(path, sizeof(path), "/sys/class/leds/mini210s:led%d/brightness", index + 1);
        write_sysfs_str(path, on ? "1" : "0");
    }
}

bool mini210s_hw_get_led(const mini210s_hw_t *hw, int index)
{
    if (index < 0 || index >= 4)
        return false;
    return hw->led_state[index];
}

void mini210s_hw_set_backlight(mini210s_hw_t *hw, int pct)
{
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    hw->backlight_pct = pct;
    if (hw->has_backlight) {
        char buf[16];
        int level = (pct * 127) / 100;
        snprintf(buf, sizeof(buf), "%d", level);
        write_sysfs_str(BL_SYSFS_PATH, buf);
    }
}

int mini210s_hw_get_backlight(const mini210s_hw_t *hw)
{
    return hw->backlight_pct;
}

double mini210s_hw_read_cpu_pct(mini210s_hw_t *hw)
{
    FILE *f = fopen("/proc/stat", "r");
    if (!f)
        return 25.0 + 15.0 * sin(hw->sim_time * 1.2);

    unsigned long long user = 0, nice = 0, sys = 0, idle = 0, iowait = 0, irq = 0, softirq = 0;
    int n = fscanf(f, "cpu %llu %llu %llu %llu %llu %llu %llu",
                   &user, &nice, &sys, &idle, &iowait, &irq, &softirq);
    fclose(f);
    if (n < 4)
        return 0.0;

    uint64_t cur_idle  = idle + iowait;
    uint64_t cur_total = user + nice + sys + idle + iowait + irq + softirq;

    double pct = 0.0;
    if (hw->prev_total > 0 && cur_total > hw->prev_total) {
        uint64_t d_total = cur_total - hw->prev_total;
        uint64_t d_idle  = cur_idle - hw->prev_idle;
        pct = 100.0 * (double)(d_total - d_idle) / (double)d_total;
    }
    hw->prev_idle  = cur_idle;
    hw->prev_total = cur_total;
    if (pct < 0.0) pct = 0.0;
    if (pct > 100.0) pct = 100.0;
    return pct;
}

int mini210s_hw_find_touch_dev(char *out_path, int out_len)
{
    for (int i = 0; i < 12; i++) {
        char dev[32];
        char name[128] = {0};
        snprintf(dev, sizeof(dev), "/dev/input/event%d", i);
        int fd = open(dev, O_RDONLY);
        if (fd < 0)
            continue;
        ioctl(fd, EVIOCGNAME(sizeof(name) - 1), name);
        close(fd);
        if (strstr(name, "GT80") || strstr(name, "Goodix") || strstr(name, "Touch") || strstr(name, "touch")) {
            snprintf(out_path, (size_t)out_len, "%s", dev);
            return 0;
        }
    }
    return -1;
}
