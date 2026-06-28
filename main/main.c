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
#include "weather_station.h"

static const char *TAG = "MAIN";

typedef enum{
    eWEATHER_STATION,
} eDISTPLAY_SHOW_t;

eDISTPLAY_SHOW_t demo_display;

void app_main(void)
{
    ESP_LOGI(TAG, "=== CYD LVGL Demo ===");

    display_init();   /* hardware + LVGL core */
    
    switch (demo_display)
    {
        case eWEATHER_STATION:
            weather_station_init();
        break;
        
        default:
            ui_init();        /* build widgets */
        break;
    }
    display_start();  /* start rendering */

    ESP_LOGI(TAG, "running");
    /* app_main may exit -- FreeRTOS tasks keep the system alive */
}