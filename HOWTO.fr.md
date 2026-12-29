# HOWTO — Réutiliser les widgets individuellement dans vos projets

*English version: [HOWTO.md](./HOWTO.md)*

Chaque widget présent dans `cairo-dashboard/widgets/` et `lvgl-dashboard/widgets/` est **autonome** : tu peux piocher uniquement ceux dont tu as besoin, les déplacer librement sur un écran `800×480` (ou autre résolution) et les réutiliser dans tes propres programmes C.

---

## 1. Réutiliser un widget Cairo 2D (ex. `ui_gauge` + `ui_scope`)

Copie dans ton nouveau projet :
- `cairo-dashboard/backend/display.h` et `display_fbdev.c` (ou `display_sdl2.c` pour PC)
- `cairo-dashboard/widgets/ui_types.h`
- Uniquement les widgets désirés, par exemple `ui_gauge.h/.c` et `ui_scope.h/.c`

Exemple complet minimal (`mon_tableau.c`) :

```c
#include "backend/display.h"
#include "widgets/ui_gauge.h"
#include "widgets/ui_scope.h"
#include <unistd.h>

int main(void)
{
    ui_display_t *d = ui_display_open("Mon Cadran", 800, 480);
    ui_gauge_t rpm;
    ui_scope_t scope;

    ui_gauge_init(&rpm, 200, 240, 150, 0, 8000, 6200,
                  "RPM", "tr/m", (ui_color_t){0.96, 0.62, 0.04, 1.0});
    ui_scope_init(&scope, (ui_rect_t){390, 90, 380, 300}, 0, 8000,
                  "COURBE RPM", (ui_color_t){0.13, 0.77, 0.37, 1.0});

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

Compilation sur la Mini210s :
```bash
gcc -O2 mon_tableau.c backend/display_fbdev.c common/mini210s_hw.c \
    widgets/ui_gauge.c widgets/ui_scope.c \
    $(pkg-config --cflags --libs cairo) -lm -o mon_tableau
```

### Astuce performance (Cortex-A8)
`ui_gauge` met automatiquement en cache son fond statique (biseau métallique, fond de cadran, zones rouges, graduations et chiffres) dans une surface Cairo hors écran. Seule l'aiguille et l'afficheur LCD interne sont redessinés à chaque image → 30 FPS fluides sans GPU.

---

## 2. Réutiliser un widget LVGL 9 (ex. compteur à aiguille `lv_mini_needle_gauge`)

Copie `lvgl-dashboard/widgets/lv_mini_widgets.h` et `lv_mini_widgets.c` dans n'importe quel projet LVGL 9 :

```c
lv_mini_needle_gauge_t vitesse = lv_mini_needle_gauge_create(
    lv_screen_active(), 300,   /* diamètre en pixels */
    0, 240, 180,               /* min, max, début zone rouge */
    "VITESSE", "km/h"
);
lv_obj_center(vitesse.scale);

/* Dans un callback lv_timer : */
lv_mini_needle_gauge_set_value(&vitesse, 118);
```

---

## 3. Connecter les capteurs réels de la Mini210s

Inclus `common/mini210s_hw.h` et `common/mini210s_hw.c` :
- `mini210s_hw_read_adc_mv(&hw, dt)` : lit le potentiomètre ADC (`0..3300 mV`)
- `mini210s_hw_set_led(&hw, 0..3, true/false)` : pilote les 4 LEDs de la carte (`sudo` requis)
- `mini210s_hw_set_backlight(&hw, 0..100)` : pilote le rétroéclairage 1-wire
- `mini210s_hw_read_cpu_pct(&hw)` : lit la charge CPU temps réel depuis `/proc/stat`

Sur un PC (ou sans droit root), la couche matérielle bascule automatiquement en simulation fluide, ce qui permet de concevoir tes tableaux de bord sur PC avant de les transférer sur la Mini210s.
