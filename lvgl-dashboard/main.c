/*
 * FriendlyARM Mini210s — LVGL 9.2 Embedded Dashboard Entry Point
 * ==============================================================
 *
 * Runs a 3-tab Material Dark dashboard on the Mini210s 800x480 LCD using
 * LVGL's built-in Linux framebuffer (/dev/fb0) and evdev (Goodix GT801)
 * drivers — no Xorg, Wayland, tslib, or 3D GPU required:
 *   - Tab 1 (Labo & Scope)     : lv_arc gauge, lv_chart scope, CPU bar,
 *                                LED1..LED4 switches, K1..K4 LEDs, backlight.
 *   - Tab 2 (Auto Aiguilles)   : dual lv_scale analog needle gauges.
 *   - Tab 3 (Meteo)            : current weather, 24h curve, 4-day forecast.
 *
 * Also displays a compact top-layer HUD showing real-time refresh rate (FPS)
 * and system CPU load (/proc/stat).
 */

#define _GNU_SOURCE
#include "lvgl.h"
#include "screens/lv_screens.h"
#include "../common/mini210s_hw.h"
#include "../common/weather_client.h"

#include <fcntl.h>
#include <linux/kd.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

static volatile sig_atomic_t g_stop = 0;
static mini210s_hw_t g_hw;
static lv_obj_t *g_perf_label = NULL;
static double g_fps_t0 = 0.0;
static int g_fps_frames = 0;

static double now_sec(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

/*
 * Silence the Linux fbcon text cursor and switch /dev/tty1 to KD_GRAPHICS so
 * console output does not overwrite the LVGL framebuffer while running.
 */
static int fbcon_hide_cursor(void)
{
    int cfd = open("/sys/class/graphics/fbcon/cursor_blink", O_WRONLY);
    if (cfd >= 0) {
        ssize_t r = write(cfd, "0\n", 2);
        (void)r;
        close(cfd);
    }
    int tty_fd = open("/dev/tty1", O_RDWR);
    if (tty_fd >= 0)
        ioctl(tty_fd, KDSETMODE, KD_GRAPHICS);
    return tty_fd;
}

/* Restore fbcon text mode and blinking cursor cleanly on exit. */
static void fbcon_restore_cursor(int tty_fd)
{
    if (tty_fd >= 0) {
        ioctl(tty_fd, KDSETMODE, KD_TEXT);
        close(tty_fd);
    }
    int cfd = open("/sys/class/graphics/fbcon/cursor_blink", O_WRONLY);
    if (cfd >= 0) {
        ssize_t r = write(cfd, "1\n", 2);
        (void)r;
        close(cfd);
    }
}

static void on_sigint(int sig)
{
    (void)sig;
    g_stop = 1;
}

/* Periodic 30 Hz LVGL timer updating animated widgets and the FPS/CPU badge. */
static void tick_timer_cb(lv_timer_t *timer)
{
    (void)timer;
    lv_screen_lab_tick(&g_hw, 0.033);
    lv_screen_auto_tick(&g_hw, 0.033);

    g_fps_frames++;
    double now = now_sec();
    if (g_fps_t0 == 0.0) {
        g_fps_t0 = now;
    } else if (now - g_fps_t0 >= 0.5) {
        double fps = (double)g_fps_frames / (now - g_fps_t0);
        double cpu = mini210s_hw_read_cpu_pct(&g_hw);
        if (g_perf_label)
            lv_label_set_text_fmt(g_perf_label, "%d FPS | CPU %d%%",
                                  (int)(fps + 0.5), (int)(cpu + 0.5));
        g_fps_t0 = now;
        g_fps_frames = 0;
    }
}

int main(int argc, char **argv)
{
    const char *city = "Paris, FR";
    double lat = 48.8566, lon = 2.3522;
    bool fetch_live = false;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--city") == 0 && i + 1 < argc) city = argv[++i];
        else if (strcmp(argv[i], "--lat") == 0 && i + 1 < argc) lat = atof(argv[++i]);
        else if (strcmp(argv[i], "--lon") == 0 && i + 1 < argc) lon = atof(argv[++i]);
        else if (strcmp(argv[i], "--live-weather") == 0) fetch_live = true;
    }

    signal(SIGINT, on_sigint);
    signal(SIGTERM, on_sigint);

    int tty_fd = fbcon_hide_cursor();

    /* Probe Mini210s hardware peripherals (ADC, LEDs, backlight, buttons, CPU). */
    mini210s_hw_init(&g_hw);

    weather_data_t weather;
    if (fetch_live)
        weather_fetch_open_meteo(&weather, city, lat, lon);
    else
        weather_load_demo(&weather, city);

    lv_init();

    /* Attach LVGL to the native Linux framebuffer (/dev/fb0). */
    lv_display_t *disp = lv_linux_fbdev_create();
    lv_linux_fbdev_set_file(disp, "/dev/fb0");

    /* Auto-detect the Goodix GT801 capacitive touchscreen via /dev/input/event*. */
    char touch_dev[64];
    if (mini210s_hw_find_touch_dev(touch_dev, sizeof(touch_dev)) == 0) {
        fprintf(stderr, "[lvgl] Touchscreen: %s\n", touch_dev);
        lv_indev_t *indev = lv_evdev_create(LV_INDEV_TYPE_POINTER, touch_dev);
        lv_indev_set_display(indev, disp);
    } else {
        fprintf(stderr, "[lvgl] No touchscreen detected (display-only mode)\n");
    }

    /* Create the 3-tab root interface: Labo & Scope | Auto (Aiguilles) | Meteo. */
    lv_obj_t *tv = lv_tabview_create(lv_screen_active());
    lv_tabview_set_tab_bar_size(tv, 44);

    lv_obj_t *t_lab  = lv_tabview_add_tab(tv, "Labo & Scope");
    lv_obj_t *t_auto = lv_tabview_add_tab(tv, "Auto (Aiguilles)");
    lv_obj_t *t_wx   = lv_tabview_add_tab(tv, "Meteo");

    lv_screen_lab_create(t_lab, &g_hw);
    lv_screen_auto_create(t_auto);
    lv_screen_weather_create(t_wx, &weather);

    /* Compact floating FPS + CPU % badge in the bottom-right corner on top layer. */
    g_perf_label = lv_label_create(lv_layer_top());
    lv_label_set_text(g_perf_label, "-- FPS | CPU --%");
    lv_obj_set_style_bg_color(g_perf_label, lv_color_hex(0x0D141F), 0);
    lv_obj_set_style_bg_opa(g_perf_label, LV_OPA_80, 0);
    lv_obj_set_style_text_color(g_perf_label, lv_color_hex(0xF2DC60), 0);
    lv_obj_set_style_pad_hor(g_perf_label, 8, 0);
    lv_obj_set_style_pad_ver(g_perf_label, 3, 0);
    lv_obj_set_style_radius(g_perf_label, 5, 0);
    lv_obj_align(g_perf_label, LV_ALIGN_BOTTOM_RIGHT, -6, -4);

    lv_timer_create(tick_timer_cb, 33, NULL);

    /* Main LVGL event loop; sleeps up to 33 ms between timer/input ticks. */
    while (!g_stop) {
        uint32_t delay_ms = lv_timer_handler();
        if (delay_ms > 33) delay_ms = 33;
        usleep(delay_ms * 1000);
    }

    fbcon_restore_cursor(tty_fd);
    return 0;
}
