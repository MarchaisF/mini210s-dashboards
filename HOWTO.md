# HOWTO — Reusing Individual Widgets in Your Own Projects

*Version française : [HOWTO.fr.md](./HOWTO.fr.md)*

Every widget in `cairo-dashboard/widgets/` and `lvgl-dashboard/widgets/` is self-contained so you can copy just the widgets you need into a new C project and rearrange them freely.

---

## 1. Reusing a Cairo 2D Widget (e.g. `ui_gauge` + `ui_scope`)

Copy into your project:
- `cairo-dashboard/backend/display.h` and `display_fbdev.c` (or `display_sdl2.c`)
- `cairo-dashboard/widgets/ui_types.h`
- Only the widgets you want, e.g. `ui_gauge.h/.c` and `ui_scope.h/.c`

Minimal 30-line dashboard example (`my_app.c`):

```c
#include "backend/display.h"
#include "widgets/ui_gauge.h"
#include "widgets/ui_scope.h"
#include <unistd.h>

int main(void)
{
    ui_display_t *d = ui_display_open("My Gauge", 800, 480);
    ui_gauge_t rpm;
    ui_scope_t scope;

    ui_gauge_init(&rpm, 200, 240, 150, 0, 8000, 6200,
                  "RPM", "tr/m", (ui_color_t){0.96, 0.62, 0.04, 1.0});
    ui_scope_init(&scope, (ui_rect_t){390, 90, 380, 300}, 0, 8000,
                  "RPM TRACE", (ui_color_t){0.13, 0.77, 0.37, 1.0});

    ui_input_t in = {0};
    double val = 1000.0;
    while (!in.quit) {
        ui_display_poll_input(d, &in);
        cairo_t *cr = ui_display_begin_frame(d);

        cairo_set_source_rgb(cr, 0.06, 0.08, 0.11);
        cairo_paint(cr);

        val = (val > 7500.0) ? 1000.0 : val + 60.0;
        ui_scope_push(&scope, val);
        ui_gauge_draw(cr, &rpm, val);
        ui_scope_draw(cr, &scope);

        ui_display_end_frame(d);
        usleep(33000);
    }
    ui_gauge_destroy(&rpm);
    ui_display_close(d);
    return 0;
}
```

Compile:
```bash
gcc -O2 my_app.c backend/display_fbdev.c common/mini210s_hw.c \
    widgets/ui_gauge.c widgets/ui_scope.c \
    $(pkg-config --cflags --libs cairo) -lm -o my_app
```

### Performance Tip (Cortex-A8)
`ui_gauge` automatically caches its static metallic bezel, dial face, warning arcs, and tick labels onto an off-screen `cairo_surface_t`. Only the needle and digital readout are redrawn each frame, keeping CPU usage low at 30 FPS on the Mini210s.

---

## 2. Reusing an LVGL 9 Widget (e.g. Real Needle Gauge `lv_mini_needle_gauge`)

Copy `lvgl-dashboard/widgets/lv_mini_widgets.h` and `lv_mini_widgets.c` into any LVGL 9 project:

```c
lv_mini_needle_gauge_t speed = lv_mini_needle_gauge_create(
    lv_screen_active(), 300,   /* diameter in px */
    0, 240, 180,               /* min, max, redline start */
    "SPEED", "km/h"
);
lv_obj_center(speed.scale);

/* Later, inside an lv_timer callback: */
lv_mini_needle_gauge_set_value(&speed, 118);
```

---

## 3. Connecting Real Mini210s Hardware

Include `common/mini210s_hw.h` and `common/mini210s_hw.c`:
- `mini210s_hw_read_adc_mv(&hw, dt)` — reads `/sys/bus/iio/devices/iio:device0/in_voltage0_raw` (`0..3300 mV`)
- `mini210s_hw_set_led(&hw, 0..3, true/false)` — controls `mini210s:led1..led4`
- `mini210s_hw_set_backlight(&hw, 0..100)` — controls `friendlyarm-1wire` backlight
- `mini210s_hw_read_cpu_pct(&hw)` — reads live CPU load from `/proc/stat`

If any sysfs node is absent (e.g. running on a PC), the helper automatically switches to smooth simulated data so you can develop and test layouts anywhere.
