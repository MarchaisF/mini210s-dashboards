/*
 * LVGL v9.2 Configuration for FriendlyARM Mini210s (800x480 Linux fbdev)
 * ======================================================================
 * Enables native Linux framebuffer (/dev/fb0) and evdev (/dev/input/event*)
 * drivers, 32-bit XRGB8888 color depth, Montserrat fonts, and required widgets
 * (lv_scale, lv_arc, lv_chart, lv_led, lv_bar, lv_switch, lv_slider, lv_tabview).
 */

/*
 * Minimal LVGL 9.2 configuration for FriendlyARM Mini210s (800x480, 32-bpp ARGB8888)
 * Uses native Linux /dev/fb0 + evdev touchscreen drivers (no X11/Wayland needed).
 */
#if 1 /* Enable content */

#ifndef LV_CONF_H
#define LV_CONF_H

#include <stdint.h>

/* Color depth: 32-bit XRGB8888 matches Mini210s s3c-fb (/dev/fb0) */
#define LV_COLOR_DEPTH 32

/* Memory pool: 16 MiB (plenty for 800x480 widgets & charts on 512 MiB RAM) */
#define LV_USE_STDLIB_MALLOC LV_STDLIB_CLIB
#define LV_USE_STDLIB_STRING LV_STDLIB_CLIB
#define LV_USE_STDLIB_SPRINTF LV_STDLIB_CLIB

/* Display & OS */
#define LV_DEF_REFR_PERIOD 30
#define LV_DPI_DEF 130
#define LV_USE_OS LV_OS_NONE
#define LV_USE_LOG 1
#define LV_LOG_LEVEL LV_LOG_LEVEL_WARN

/* Linux framebuffer (/dev/fb0) + evdev touchscreen (Goodix GT801) */
#define LV_USE_LINUX_FBDEV 1
#define LV_LINUX_FBDEV_BSD 0
#define LV_LINUX_FBDEV_RENDER_MODE LV_DISPLAY_RENDER_MODE_PARTIAL
#define LV_LINUX_FBDEV_BUFFER_COUNT 2
#define LV_LINUX_FBDEV_BUFFER_SIZE 60

#define LV_USE_EVDEV 1

/* Built-in Montserrat fonts */
#define LV_FONT_MONTSERRAT_12 1
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_MONTSERRAT_20 1
#define LV_FONT_MONTSERRAT_28 1
#define LV_FONT_MONTSERRAT_40 1
#define LV_FONT_DEFAULT &lv_font_montserrat_14

/* Theme */
#define LV_USE_THEME_DEFAULT 1
#define LV_THEME_DEFAULT_DARK 1

/* Widgets used by mini210s-dashboards */
#define LV_USE_ARC      1
#define LV_USE_BAR      1
#define LV_USE_BUTTON   1
#define LV_USE_CHART    1
#define LV_USE_LABEL    1
#define LV_USE_LED      1
#define LV_USE_LINE     1
#define LV_USE_SCALE    1
#define LV_USE_SLIDER   1
#define LV_USE_SWITCH   1
#define LV_USE_TABVIEW  1

/* Layouts */
#define LV_USE_FLEX 1
#define LV_USE_GRID 1

#endif /* LV_CONF_H */
#endif /* End of "Content enable" */
