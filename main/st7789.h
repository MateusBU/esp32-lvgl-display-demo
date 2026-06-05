#pragma once
/*
 * st7789.h
 *
 * ST7789 low-level driver for CYD (ESP32-2432S028).
 * Handles SPI bus initialization, GPIO setup, display register
 * initialization, and the LVGL flush callback.
 *
 * Pin mapping:
 *   MOSI = GPIO 13
 *   MISO = GPIO 12  (shared with XPT2046 touch controller)
 *   SCK  = GPIO 14
 *   CS   = GPIO 15
 *   DC   = GPIO  2
 *   BL   = GPIO 21 and 27 (both forced HIGH -- varies by board revision)
 */

#include "lvgl.h"

/* Display resolution */
#define DISP_W  240
#define DISP_H  320

/* Display pin definitions */
#define PIN_MOSI   13
#define PIN_MISO   12
#define PIN_SCK    14
#define PIN_CS     15
#define PIN_DC      2
#define PIN_BL_21  21
#define PIN_BL_27  27

/**
 * Initialize the SPI2 bus, GPIO pins, backlight, and ST7789 registers.
 * Must be called once before any drawing or touch operations.
 */
void st7789_init(void);

/**
 * LVGL flush callback.
 * Transfers the rendered pixel buffer to the display via SPI DMA.
 * Calls lv_display_flush_ready() when the transfer is complete.
 */
void st7789_flush(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map);