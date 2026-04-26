# CYD + LVGL — ESP-IDF Demo

A minimal but complete LVGL v9 demo for the **ESP32-2432S028** ("Cheap Yellow Display") running on **ESP-IDF**, with no Arduino dependency.

---

## Table of Contents

- [Hardware](#hardware)
  - [Display pin mapping](#display-pin-mapping)
  - [SD card pin mapping](#sd-card-pin-mapping-not-used-in-this-demo)
- [Software stack](#software-stack)
- [Project structure](#project-structure)
- [What the demo shows](#what-the-demo-shows)
- [Key implementation details](#key-implementation-details)
  - [Byte-swap](#byte-swap-most-important-gotcha)
  - [Tick source](#tick-source)
  - [LVGL handler task](#lvgl-handler-task)
  - [Fonts](#fonts)
- [Build & flash](#build--flash)
- [Troubleshooting](#troubleshooting)
- [License](#license)

---

## Hardware

| Board | ESP32-2432S028 (Cheap Yellow Display) |
|---|---|
| MCU | ESP32 (Xtensa dual-core, 240 MHz) |
| Display | ST7789, 240 × 320, SPI |
| Touch | XPT2046 (not used in this demo) |
| Audio amp | LTK8002D (not used in this demo) |

### Display pin mapping

| Signal | GPIO |
|--------|------|
| DC | 2 |
| CS | 15 |
| SCK | 14 |
| MOSI | 13 |
| Backlight | 21 and 27 (both forced HIGH — varies by board revision) |

### SD card pin mapping (not used in this demo)

| Signal | GPIO |
|--------|------|
| CS | 5 |
| MISO | 19 |
| MOSI | 23 |
| SCK | 18 |

---

## Software stack

| Component | Version |
|-----------|---------|
| ESP-IDF | v5.x |
| LVGL | ^9.2.0 (fetched automatically via idf_component.yml) |

---

## Project structure

```
cyd_lvgl/
├── CMakeLists.txt          # root build file
├── sdkconfig.defaults      # pre-configured Kconfig values
└── main/
    ├── CMakeLists.txt
    ├── idf_component.yml   # pulls LVGL from components.espressif.com
    ├── lv_conf.h           # LVGL configuration
    ├── st7789.h            # driver public API
    ├── st7789.c            # ST7789 SPI driver + LVGL flush callback
    └── main.c              # app entry point + UI
```

---

## What the demo shows

- Dark-themed screen (`#1A1A2E` background)
- **Title** — "CYD + LVGL" in Montserrat 32, red (`#E94560`)
- **Animated arc** — sweeps 0 → 100 % in a loop, with the current value displayed in the centre
- **Click counter button** — tap it to increment the counter
- **FPS label** — live frames-per-second counter, updated every second

---

## Key implementation details

### Byte-swap (most important gotcha)

The ST7789 expects RGB565 pixels in **big-endian** order. In LVGL v9 the old `LV_COLOR_16_SWAP` define no longer exists. The correct solution is:

```c
lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565_SWAPPED);
```

This tells LVGL to swap the bytes during rendering, so the buffer arriving at the flush callback is already in the right order for the display.

### Tick source

The LVGL tick is driven by an **`esp_timer` periodic callback** (1 ms interval) instead of a dedicated FreeRTOS task. This avoids the task watchdog trigger that occurs when a high-priority tick task starves the IDLE task.

```c
const esp_timer_create_args_t tick_args = {
    .callback = lvgl_tick_cb,   // calls lv_tick_inc(1)
    .name     = "lvgl_tick",
};
esp_timer_start_periodic(tick_timer, 1000); // 1000 µs = 1 ms
```

### LVGL handler task

`lv_timer_handler()` runs in a single FreeRTOS task at **priority 2**, well below the system tasks, so the IDLE task and watchdog always get CPU time.

### Fonts

Montserrat fonts must be enabled both in `lv_conf.h` **and** in `sdkconfig.defaults` (Kconfig controls which font data is compiled in when using the ESP-IDF component):

```
CONFIG_LV_FONT_MONTSERRAT_20=y
CONFIG_LV_FONT_MONTSERRAT_24=y
CONFIG_LV_FONT_MONTSERRAT_32=y
CONFIG_LV_FONT_DEFAULT_MONTSERRAT_20=y
```

---

## Build & flash

```bash
# 1. Set target
idf.py set-target esp32

# 2. Build (LVGL is downloaded automatically on first run)
idf.py build

# 3. Flash and open serial monitor
idf.py -p /dev/ttyUSB0 flash monitor
```

> **Note:** if you have a `sdkconfig` file left over from a previous build, delete it before building so that `sdkconfig.defaults` is re-applied:
> ```bash
> rm -f sdkconfig && idf.py build
> ```

---

## Troubleshooting

| Symptom | Cause | Fix |
|---------|-------|-----|
| Screen completely black, no backlight | Wrong BL pin | Both GPIO 21 and 27 are forced HIGH; check your board revision |
| Pixels look like black/white noise on text | RGB565 byte order wrong | Ensure `lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565_SWAPPED)` |
| Task watchdog triggered by `lvgl_tick` | Tick task running at max priority | Use `esp_timer` instead of a dedicated task (already done in this project) |
| Font not found / linker error | Font not enabled in Kconfig | Add `CONFIG_LV_FONT_MONTSERRAT_XX=y` to `sdkconfig.defaults` and rebuild |
| Colors inverted | MADCTL byte wrong for your panel | Try adding `send_cmd(0x21)` (INVON) after `ST_DISPON` in `st7789_init()` |

---

## License

This project is released into the public domain. LVGL is licensed under MIT.