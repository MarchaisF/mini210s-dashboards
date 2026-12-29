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
#include <unistd.h>

static volatile sig_atomic_t g_stop = 0;
static mini210s_hw_t g_hw;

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

static void tick_timer_cb(lv_timer_t *timer)
{
    (void)timer;
    lv_screen_lab_tick(&g_hw, 0.033);
    lv_screen_auto_tick(&g_hw, 0.033);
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

    mini210s_hw_init(&g_hw);

    weather_data_t weather;
    if (fetch_live)
        weather_fetch_open_meteo(&weather, city, lat, lon);
    else
        weather_load_demo(&weather, city);

    lv_init();

    /* Native Linux framebuffer (/dev/fb0) */
    lv_display_t *disp = lv_linux_fbdev_create();
    lv_linux_fbdev_set_file(disp, "/dev/fb0");

    /* Auto-detect Goodix GT801 capacitive touchscreen */
    char touch_dev[64];
    if (mini210s_hw_find_touch_dev(touch_dev, sizeof(touch_dev)) == 0) {
        fprintf(stderr, "[lvgl] Touchscreen: %s\n", touch_dev);
        lv_indev_t *indev = lv_evdev_create(LV_INDEV_TYPE_POINTER, touch_dev);
        lv_indev_set_display(indev, disp);
    } else {
        fprintf(stderr, "[lvgl] No touchscreen detected (display-only mode)\n");
    }

    /* 3-tab interface: Labo & Scope | Auto Cluster (Needles) | Meteo */
    lv_obj_t *tv = lv_tabview_create(lv_screen_active());
    lv_tabview_set_tab_bar_size(tv, 44);

    lv_obj_t *t_lab  = lv_tabview_add_tab(tv, "Labo & Scope");
    lv_obj_t *t_auto = lv_tabview_add_tab(tv, "Auto (Aiguilles)");
    lv_obj_t *t_wx   = lv_tabview_add_tab(tv, "Meteo");

    lv_screen_lab_create(t_lab, &g_hw);
    lv_screen_auto_create(t_auto);
    lv_screen_weather_create(t_wx, &weather);

    lv_timer_create(tick_timer_cb, 33, NULL);

    while (!g_stop) {
        uint32_t delay_ms = lv_timer_handler();
        if (delay_ms > 33) delay_ms = 33;
        usleep(delay_ms * 1000);
    }

    fbcon_restore_cursor(tty_fd);
    return 0;
}
