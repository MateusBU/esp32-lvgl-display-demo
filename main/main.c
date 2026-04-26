/*
 * CYD (ESP32-2432S028) + LVGL demo
 *
 * Fonts used:
 *   lv_font_montserrat_32  — title
 *   lv_font_montserrat_24  — button label, FPS
 *   lv_font_montserrat_20  — arc center value
 *
 * Tick source : esp_timer periodic callback (no dedicated task)
 * LVGL handler: single FreeRTOS task at priority 2
 */

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "lvgl.h"
#include "st7789.h"

static const char *TAG = "MAIN";

/* ── LVGL draw buffers (1/10 of screen) ──────────────────────── */
#define BUF_LINES 32
static lv_color_t draw_buf_1[DISP_W * BUF_LINES];
static lv_color_t draw_buf_2[DISP_W * BUF_LINES];

/* ── UI widgets ───────────────────────────────────────────────── */
static lv_obj_t *label_fps;
static lv_obj_t *label_btn;
static lv_obj_t *label_arc_val;
static lv_obj_t *arc;
static int       click_count = 0;

/* ── LVGL tick via esp_timer ──────────────────────────────────── */
static void lvgl_tick_cb(void *arg)
{
    (void)arg;
    lv_tick_inc(1);
}

/* ── LVGL handler task ────────────────────────────────────────── */
static void lvgl_handler_task(void *arg)
{
    (void)arg;

    uint32_t last_fps_ms = lv_tick_get();
    uint32_t frame_count = 0;
    uint32_t arc_tick    = 0;

    while (1) {
        uint32_t sleep_ms = lv_timer_handler();
        if (sleep_ms == 0 || sleep_ms > 10) sleep_ms = 10;

        /* Animate arc value 0 → 100 → 0 ... */
        arc_tick += sleep_ms;
        if (arc_tick >= 30) {
            arc_tick = 0;
            int val = lv_arc_get_value(arc);
            val = (val >= 100) ? 0 : val + 1;
            lv_arc_set_value(arc, val);

            /* Update the number shown inside the arc */
            char buf[16];
            snprintf(buf, sizeof(buf), "%d%%", val);
            lv_label_set_text(label_arc_val, buf);
        }

        /* FPS counter — updated every second */
        frame_count++;
        uint32_t now = lv_tick_get();
        if (now - last_fps_ms >= 1000) {
            char buf[32];
            snprintf(buf, sizeof(buf), "FPS: %lu", frame_count);
            lv_label_set_text(label_fps, buf);
            frame_count  = 0;
            last_fps_ms  = now;
        }

        vTaskDelay(pdMS_TO_TICKS(sleep_ms));
    }
}

/* ── Button click callback ────────────────────────────────────── */
static void btn_event_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        click_count++;
        char buf[32];
        snprintf(buf, sizeof(buf), "Clicks: %d", click_count);
        lv_label_set_text(label_btn, buf);
    }
}

/* ── Build the UI ─────────────────────────────────────────────── */
static void build_ui(void)
{
    lv_obj_t *scr = lv_screen_active();

    /* Dark background */
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x1A1A2E), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, LV_PART_MAIN);

    /* ── Title (font 32) ── */
    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "CYD + LVGL");
    lv_obj_set_style_text_color(title, lv_color_hex(0xE94560), LV_PART_MAIN);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_32, LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    /* ── Arc (animated ring, 140x140) ── */
    arc = lv_arc_create(scr);
    lv_obj_set_size(arc, 140, 140);
    lv_arc_set_range(arc, 0, 100);
    lv_arc_set_value(arc, 0);
    lv_obj_set_style_arc_color(arc, lv_color_hex(0xE94560), LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(arc, lv_color_hex(0x16213E), LV_PART_MAIN);
    lv_obj_set_style_arc_width(arc, 12, LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(arc, 12, LV_PART_MAIN);
    lv_obj_remove_flag(arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_align(arc, LV_ALIGN_CENTER, 0, -10);

    /* Percentage label inside the arc (font 20) */
    label_arc_val = lv_label_create(scr);
    lv_label_set_text(label_arc_val, "0%");
    lv_obj_set_style_text_color(label_arc_val, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_text_font(label_arc_val, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_align_to(label_arc_val, arc, LV_ALIGN_CENTER, 0, 0);

    /* ── Button (font 24) ── */
    lv_obj_t *btn = lv_button_create(scr);
    lv_obj_set_size(btn, 200, 52);
    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -36);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0xE94560), LV_PART_MAIN);
    lv_obj_set_style_radius(btn, 10, LV_PART_MAIN);
    lv_obj_add_event_cb(btn, btn_event_cb, LV_EVENT_CLICKED, NULL);

    label_btn = lv_label_create(btn);
    lv_label_set_text(label_btn, "Clicks: 0");
    lv_obj_set_style_text_color(label_btn, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_text_font(label_btn, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_center(label_btn);

    /* ── FPS counter (font 20, bottom-left) ── */
    label_fps = lv_label_create(scr);
    lv_label_set_text(label_fps, "FPS: --");
    lv_obj_set_style_text_color(label_fps, lv_color_hex(0x888888), LV_PART_MAIN);
    lv_obj_set_style_text_font(label_fps, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_align(label_fps, LV_ALIGN_BOTTOM_LEFT, 8, -8);
}

/* ── Entry point ──────────────────────────────────────────────── */
void app_main(void)
{
    ESP_LOGI(TAG, "=== CYD LVGL Demo ===");

    /* 1. Hardware */
    st7789_init();

    /* 2. LVGL core */
    lv_init();

    /* 3. Display driver */
    lv_display_t *disp = lv_display_create(DISP_W, DISP_H);
    lv_display_set_flush_cb(disp, st7789_flush);
    lv_display_set_buffers(disp, draw_buf_1, draw_buf_2,
                           sizeof(draw_buf_1), LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565_SWAPPED);

    /* 4. Tick via esp_timer (1 ms, no dedicated task) */
    const esp_timer_create_args_t tick_args = {
        .callback = lvgl_tick_cb,
        .name     = "lvgl_tick",
    };
    esp_timer_handle_t tick_timer;
    ESP_ERROR_CHECK(esp_timer_create(&tick_args, &tick_timer));
    ESP_ERROR_CHECK(esp_timer_start_periodic(tick_timer, 1000)); /* 1000 us = 1 ms */

    /* 5. Build UI */
    build_ui();

    /* 6. LVGL handler task */
    xTaskCreate(lvgl_handler_task, "lvgl_handler", 8192, NULL, 2, NULL);

    ESP_LOGI(TAG, "UI running");
}
