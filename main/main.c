/*
 * main.c
 *
 * Entry point -- wires the layers together and exits.
 * All hardware, LVGL, and UI logic lives in their own modules.
 *
 *   display_init()  -- ST7789 + LVGL core + driver registration  (display.c)
 *   ui_init()       -- widget creation                            (ui.c)
 *   display_start() -- tick timer + handler task                  (display.c)
 */

#include "esp_log.h"
#include "display.h"
#include "ui.h"

static const char *TAG = "MAIN";

void app_main(void)
{
    ESP_LOGI(TAG, "=== CYD LVGL Demo ===");

    display_init();   /* hardware + LVGL core */
    ui_init();        /* build widgets        */
    display_start();  /* start rendering      */

    ESP_LOGI(TAG, "running");
    /* app_main may exit -- FreeRTOS tasks keep the system alive */
}