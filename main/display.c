/*
 * display.c
 *
 * Owns everything related to getting pixels onto the screen:
 *   - LVGL draw buffers
 *   - lv_display_t registration (flush callback, color format, buffers)
 *   - esp_timer tick source (1 ms, no dedicated task)
 *   - LVGL handler FreeRTOS task (also drives ui_tick)
 *
 * The raw ST7789 SPI hardware is handled by st7789.c / st7789.h.
 * UI widget animation is handled by ui.c / ui.h via ui_tick().
 */

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "lvgl.h"

#include "display.h"
#include "st7789.h"
#include "touch.h"
#include "ui.h"

static const char *TAG = "DISPLAY";

/* -- Draw buffers (1/10 of screen = 240 ?? 32 ?? 2 bytes each) --- */
#define DRAW_BUF_LINES  32
static lv_color_t draw_buf_1[DISP_W * DRAW_BUF_LINES];
static lv_color_t draw_buf_2[DISP_W * DRAW_BUF_LINES];

/* -- Tick source ------------------------------------------------ */
static void tick_cb(void *arg)
{
    (void)arg;
    lv_tick_inc(1);
}

/* -- Handler task ----------------------------------------------- */
static void handler_task(void *arg)
{
    (void)arg;
    uint32_t last_ms = lv_tick_get();

    while (1) {
        uint32_t now      = lv_tick_get();
        uint32_t delta_ms = now - last_ms;
        last_ms           = now;

        /* Drive UI animations */
        //ui_tick(delta_ms);

        /* Let LVGL render and report how long we can sleep */
        uint32_t sleep_ms = lv_timer_handler();
        if (sleep_ms == 0 || sleep_ms > 10) sleep_ms = 10;

        vTaskDelay(pdMS_TO_TICKS(sleep_ms));
    }
}

/* -- Public API ------------------------------------------------- */

void display_init(void)
{
    /* 1. ST7789 hardware (SPI bus, GPIO, display registers) */
    st7789_init();

    /* 2. LVGL core */
    lv_init();
    
    /* 3. Register display driver */
    lv_display_t *disp = lv_display_create(DISP_W, DISP_H);
    lv_display_set_flush_cb(disp, st7789_flush);
    lv_display_set_buffers(disp, draw_buf_1, draw_buf_2,
            sizeof(draw_buf_1), LV_DISPLAY_RENDER_MODE_PARTIAL);
        
    /*
     * RGB565_SWAPPED: LVGL swaps the two bytes of each pixel during render
     * so the buffer is already in big-endian order when it reaches st7789_flush.
     * This replaces the removed LV_COLOR_16_SWAP from LVGL v8.
     */
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565_SWAPPED);

    /* 4. Touch controller -- added to existing SPI2 bus, registered as LVGL indev */
    touch_init();
    touch_register_lvgl();

    ESP_LOGI(TAG, "display_init done (%dx%d)", DISP_W, DISP_H);
}

void display_start(void)
{
    /* Tick source via esp_timer -- avoids starving IDLE (no dedicated task) */
    const esp_timer_create_args_t tick_args = {
        .callback = tick_cb,
        .name     = "lvgl_tick",
    };
    esp_timer_handle_t tick_timer;
    ESP_ERROR_CHECK(esp_timer_create(&tick_args, &tick_timer));
    ESP_ERROR_CHECK(esp_timer_start_periodic(tick_timer, 1000)); /* 1000 us = 1 ms */

    /* LVGL handler at low priority so system tasks always get CPU time */
    xTaskCreate(handler_task, "lvgl_handler", 8192, NULL, 2, NULL);

    ESP_LOGI(TAG, "display_start done");
}