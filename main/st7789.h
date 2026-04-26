#pragma once
/*
 * ST7789 low-level driver for CYD (ESP32-2432S028)
 * Exposes only what LVGL needs: init + flush callback.
 */
#include "lvgl.h"

/* Display resolution */
#define DISP_W  240
#define DISP_H  320

/* Pin definitions */
#define PIN_MOSI  13
#define PIN_SCK   14
#define PIN_CS    15
#define PIN_DC     2
#define PIN_BL_21 21
#define PIN_BL_27 27   /* some CYD variants use GPIO27 for backlight */

/*
 * Initialize ST7789 hardware (SPI bus, GPIO, display registers).
 * Must be called once before lv_display_create().
 */
void st7789_init(void);

/*
 * LVGL flush callback.
 * Copies the rendered pixel buffer to the display via SPI.
 */
void st7789_flush(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map);
