# FriendlyARM Mini210s — Tableaux de Bord Embarqués (Cairo 2D & LVGL 9)

*English version: [README.md](./README.md) — Guide de réutilisation des widgets : [HOWTO.fr.md](./HOWTO.fr.md)*

Une alternative moderne et modulaire à l'ancien **Qt-Embedded** pour la carte **FriendlyARM Mini210s** (`S5PV210` Cortex-A8 à 1 GHz, écran `800×480` `/dev/fb0`, tactile capacitif Goodix GT801, Debian 13 `armhf`, sans GPU 3D).

Ce dépôt propose **deux implémentations complètes et indépendantes** côte à côte :

| Implémentation | Style visuel | Dépendances | Cibles |
| :--- | :--- | :--- | :--- |
| **[`cairo-dashboard/`](./cairo-dashboard/)** | **Réaliste / Industriel** (biseaux aluminium, reflets de verre, oscilloscope phosphore, météo vectorielle) | `libcairo2-dev` (léger, compilé en ~2 s) | `/dev/fb0` + `evdev` (Mini210s) & `SDL2` (PC) |
| **[`lvgl-dashboard/`](./lvgl-dashboard/)** | **Moderne Flat / Material Dark** (compteurs à aiguille `lv_scale`, `lv_arc`, `lv_chart`, `lv_switch`, `lv_slider`) | LVGL officiel `v9.2.2` (`make fetch-lvgl`) | `fbdev` + `evdev` natifs Linux (Mini210s) |
| **[`dual-sdl2-drm/`](./dual-sdl2-drm/)** | **Double écran SDL2 + DRM/KMS** (LCD `800×480` bargraphes + HDMI `1920×1080` oscilloscope indépendants, double-buffering sans tearing) | `libsdl2-dev`, `libdrm-dev` | `/dev/dri/card0` direct (sans Xorg/Wayland/GPU 3D) |
| **[`preview/dashboard-preview.html`](./preview/dashboard-preview.html)** | Aperçu interactif `800×480` comparant les deux styles | N'importe quel navigateur | Aperçu immédiat sans compilation |

---

## Les 3 écrans inclus (en Cairo ET en LVGL 9)

1. **Labo & Oscilloscope** — Cadran analogique / arc, oscilloscope temps réel (branché sur le potentiomètre ADC `AIN0` de la Mini210s ou en simulation), afficheur OLED, bargraphe CPU, 4 switches lumineux (`LED1..LED4`) et slider rétroéclairage 1-wire.
2. **Tableau de bord Automobile** — Double compteur à aiguille animée (compte-tours `0–8000 tr/m`, vitesse `0–240 km/h`, zones rouges), rapport engagé, ordinateur de bord, température eau et carburant. En mode *Matériel* sur la Mini210s, le potentiomètre sert de pédale d'accélérateur !
3. **Station Météo** — Météo actuelle, courbe de température sur 24 h et prévisions sur 4 jours. Fonctionne hors ligne en mode démo ou en temps réel via l'API gratuite [Open-Meteo](https://open-meteo.com/) avec `--live-weather`.

---

## Démarrage rapide sur Mini210s (Debian 13 `armhf`)

### 1. Compiler et lancer la version Cairo 2D (recommandée pour un style réaliste)

```bash
sudo apt update
sudo apt install build-essential pkg-config libcairo2-dev curl

cd cairo-dashboard
make
sudo ./mini210s-cairo-fbdev
# Ou avec la météo temps réel de ta ville :
sudo ./mini210s-cairo-fbdev --live-weather --city "Lyon, FR" --lat 45.7640 --lon 4.8357
```

**Aperçu sur PC (fenêtre SDL2 + souris) :**
```bash
sudo apt install libsdl2-dev libcairo2-dev
cd cairo-dashboard
make BACKEND=sdl2
./mini210s-cairo-sdl2
```

### 2. Compiler et lancer la version LVGL 9.2 (avec compteurs à aiguille `lv_scale`)

```bash
cd lvgl-dashboard
make fetch-lvgl     # clone LVGL v9.2.2 (une seule fois)
make -j$(nproc)
sudo ./mini210s-lvgl-fbdev
```

### 3. Compiler et lancer l'exemple double écran SDL2 + DRM/KMS (LCD `800×480` + HDMI `1920×1080`)

```bash
sudo apt install libsdl2-dev libdrm-dev
cd dual-sdl2-drm
make
sudo ./mini210s-dual-sdl2        # tourne jusqu'à Ctrl+C (ou durée en secondes en argument)
```
