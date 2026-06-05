#pragma once
/*
 * display.h
 *
 * LVGL display layer for the CYD (ESP32-2432S028).
 * Owns the draw buffers, wires the ST7789 flush callback to LVGL,
 * and starts the tick source and handler task.
 *
 * Call order:
 *   1. display_init()   -- hardware + LVGL core + driver registration
 *   2. display_start()  -- tick timer + handler task
 */

/**
 * Initialize ST7789 hardware, LVGL core, and register the display driver.
 * Must be called before any lv_* UI calls.
 */
void display_init(void);

/**
 * Start the esp_timer tick source and the LVGL handler FreeRTOS task.
 * Must be called after display_init() and after the UI has been built.
 */
void display_start(void);