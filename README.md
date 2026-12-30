# FriendlyARM Mini210s — Embedded Dashboards (Cairo 2D & LVGL 9)

*Version française : [README.fr.md](./README.fr.md) — Widget Reuse Guide: [HOWTO.md](./HOWTO.md)*

A modern, modular replacement for legacy **Qt-Embedded** on the **FriendlyARM Mini210s** (`S5PV210` Cortex-A8 @ 1 GHz, `800×480` `/dev/fb0`, Goodix GT801 touchscreen, Debian 13 `armhf`, no 3D GPU required).

This repository provides **two complete, independent implementations** side by side so you can choose (or mix) the style that best fits your project:

| Implementation | Visual Style | Dependencies | Target Backends |
| :--- | :--- | :--- | :--- |
| **[`cairo-dashboard/`](./cairo-dashboard/)** | **Realistic / Industrial** (brushed metallic bezels, glass glare, phosphor oscilloscope, vector weather) | `libcairo2-dev` (tiny, ~2 s build) | `/dev/fb0` + `evdev` (Mini210s) & `SDL2` (PC preview) |
| **[`lvgl-dashboard/`](./lvgl-dashboard/)** | **Modern Flat / Material Dark** (`lv_scale` needle gauges, `lv_arc`, `lv_chart`, `lv_switch`, `lv_slider`) | Official LVGL `v9.2.2` (`make fetch-lvgl`) | Native Linux `fbdev` + `evdev` (Mini210s) |
| **[`dual-sdl2-drm/`](./dual-sdl2-drm/)** | **Dual-Display SDL2 + DRM/KMS** (independent `800×480` LCD bargraphs + `1920×1080` HDMI oscilloscope, double-buffered zero-tearing) | `libsdl2-dev`, `libdrm-dev` | Direct `/dev/dri/card0` (no Xorg/Wayland/3D GPU) |
| **[`preview/dashboard-preview.html`](./preview/dashboard-preview.html)** | Interactive `800×480` browser mockup comparing all screens | Any web browser | Instant visual preview |

---

## Included Screens (in both Cairo and LVGL 9)

1. **Lab & Oscilloscope** — Analog/arc gauge, real-time oscilloscope (fed by Mini210s ADC `AIN0` potentiometer or simulation), OLED readout, CPU bargraph, 4 illuminated switches (`LED1..LED4`), and 1-wire backlight slider.
2. **Automotive Cluster** — Dual animated needle gauges (RPM `0–8000`, Speed `0–240 km/h`, redline zones), gear indicator, trip computer, coolant & fuel bars. When running in Hardware mode on the Mini210s, the onboard potentiometer acts as the throttle pedal!
3. **Weather Station** — Current conditions, 24-hour temperature curve, and 4-day forecast. Works offline in Demo mode or fetches live forecasts from [Open-Meteo](https://open-meteo.com/) (free, no API key) via `--live-weather`.

---

## Quick Start on Mini210s (Debian 13 `armhf`)

### 1. Build & run the Cairo 2D dashboard (recommended for realistic instruments)

```bash
sudo apt update
sudo apt install build-essential pkg-config libcairo2-dev curl

cd cairo-dashboard
make
sudo ./mini210s-cairo-fbdev
# Or with live weather for your city:
sudo ./mini210s-cairo-fbdev --live-weather --city "Lyon, FR" --lat 45.7640 --lon 4.8357
```

**PC Desktop Preview (SDL2 window + mouse):**
```bash
sudo apt install libsdl2-dev libcairo2-dev
cd cairo-dashboard
make BACKEND=sdl2
./mini210s-cairo-sdl2
```

### 2. Build & run the LVGL 9.2 dashboard (with `lv_scale` needle gauges)

```bash
cd lvgl-dashboard
make fetch-lvgl     # shallow-clones LVGL v9.2.2 (one-time)
make -j$(nproc)
sudo ./mini210s-lvgl-fbdev
```

### 3. Build & run the Dual-Display SDL2 + DRM/KMS example (LCD `800×480` + HDMI `1920×1080`)

```bash
sudo apt install libsdl2-dev libdrm-dev
cd dual-sdl2-drm
make
sudo ./mini210s-dual-sdl2        # run until Ctrl+C (or pass duration in seconds)
```

---

## Repository Layout

```text
mini210s-dashboards/
├── common/                 # Shared Mini210s sysfs/evdev hardware & Open-Meteo client
├── cairo-dashboard/
│   ├── backend/            # /dev/fb0 + GT801 evdev  |  SDL2 desktop preview
│   ├── widgets/            # 7 standalone C widgets (ui_gauge, ui_scope, ui_digit, ...)
│   └── screens/            # Lab, Automotive Cluster, Weather Station
├── lvgl-dashboard/
│   ├── widgets/            # Reusable LVGL 9 wrappers (lv_scale needle, arc, chart)
│   └── screens/            # Lab, Automotive Cluster (needles), Weather Station
├── preview/
│   └── dashboard-preview.html
├── HOWTO.md / HOWTO.fr.md  # Step-by-step guide to reusing individual widgets
```
