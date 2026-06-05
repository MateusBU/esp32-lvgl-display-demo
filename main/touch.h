#pragma once
/*
 * touch.h
 *
 * XPT2046 resistive touch controller driver for CYD (ESP32-2432S028).
 * Shares SPI2 bus with the ST7789 display (same MOSI/SCK/MISO).
 *
 * Pin mapping:
 *   MISO = GPIO 12   (shared with display bus)
 *   MOSI = GPIO 13   (shared with display bus)
 *   SCK  = GPIO 14   (shared with display bus)
 *   CS   = GPIO 33   (dedicated to XPT2046)
 *   IRQ  = GPIO 36   (active LOW when screen is touched)
 *
 * Call order:
 *   1. touch_init()           -- add XPT2046 device to existing SPI2 bus
 *   2. touch_register_lvgl()  -- register LVGL indev driver
 *
 * touch_init() must be called AFTER st7789_init() so the SPI2 bus
 * already exists when the XPT2046 device is added.
 */

#include <stdbool.h>
#include <stdint.h>
#include "lvgl.h"

/* XPT2046 dedicated pins */
#define PIN_TOUCH_CS  33
#define PIN_TOUCH_IRQ 36

/**
 * Add the XPT2046 SPI device to the existing SPI2 bus.
 * Must be called after st7789_init().
 */
void touch_init(void);

/**
 * Register the XPT2046 as an LVGL input device.
 * Must be called after lv_init().
 */
void touch_register_lvgl(void);

/**
 * Read a touch sample.
 * Returns true if the screen is currently pressed, false otherwise.
 * x and y are set to display coordinates when returning true.
 */
bool touch_read(int16_t *x, int16_t *y);