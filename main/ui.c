/*
 * ui.c
 *
 * All LVGL widget creation and animation logic lives here.
 * Nothing in this file touches hardware directly.
 */

#include <stdio.h>
#include "esp_log.h"
#include "lvgl.h"
#include "ui.h"

static const char *TAG = "UI";
/* -- Color palette ---------------------------------------------- */
#define COLOR_BG        0x34D597
#define COLOR_GRAD_BG   0x18B5DC
#define COLOR_SURFACE   0x0E3D48
#define COLOR_ACCENT    0xE94560
#define COLOR_TEXT_DIM  0x0E3D48

/* -- Widget handles (private) ----------------------------------- */
static lv_obj_t *arc;
static lv_obj_t *label_arc_val;
static lv_obj_t *label_btn;
static lv_obj_t *label_fps;

/* -- Internal state --------------------------------------------- */
static int      click_count  = 0;
static uint32_t arc_accum_ms = 0;
static uint32_t fps_accum_ms = 0;
static uint32_t fps_frames   = 0;

/* -- Button event ----------------------------------------------- */
static void on_btn_click(lv_event_t *e)
{
    (void)e;
    click_count++;
    char buf[32];
    ESP_LOGI(TAG, "CLICKED: %d", click_count);
    snprintf(buf, sizeof(buf), "Clicks: %d", click_count);
    lv_label_set_text(label_btn, buf);
}

/* -- Widget builders (private) ---------------------------------- */

static void create_title(lv_obj_t *parent)
{
    lv_obj_t *obj = lv_label_create(parent);
    lv_label_set_text(obj, "CYD + LVGL");
    lv_obj_set_style_text_color(obj, lv_color_hex(COLOR_ACCENT), LV_PART_MAIN);
    lv_obj_set_style_text_font(obj, &lv_font_montserrat_32, LV_PART_MAIN);
    lv_obj_align(obj, LV_ALIGN_TOP_MID, 0, 10);
}

static void create_arc(lv_obj_t *parent)
{
    arc = lv_arc_create(parent);
    lv_obj_set_size(arc, 140, 140);
    lv_arc_set_range(arc, 0, 100);
    lv_arc_set_value(arc, 0);
    lv_obj_set_style_arc_color(arc, lv_color_hex(COLOR_ACCENT),   LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(arc, lv_color_hex(COLOR_SURFACE),  LV_PART_MAIN);
    lv_obj_set_style_arc_width(arc, 12, LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(arc, 12, LV_PART_MAIN);
    lv_obj_remove_flag(arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_align(arc, LV_ALIGN_CENTER, 0, -10);

    label_arc_val = lv_label_create(parent);
    lv_label_set_text(label_arc_val, "0%");
    lv_obj_set_style_text_color(label_arc_val, lv_color_hex(COLOR_SURFACE), LV_PART_MAIN);
    lv_obj_set_style_text_font(label_arc_val, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_align_to(label_arc_val, arc, LV_ALIGN_CENTER, 0, 0);
}

static void create_button(lv_obj_t *parent)
{
    lv_obj_t *btn = lv_button_create(parent);
    lv_obj_set_size(btn, 200, 52);
    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -36);
    lv_obj_set_style_bg_color(btn, lv_color_hex(COLOR_ACCENT), LV_PART_MAIN);
    lv_obj_set_style_radius(btn, 10, LV_PART_MAIN);
    lv_obj_add_flag(btn, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(btn, on_btn_click, LV_EVENT_SHORT_CLICKED, NULL);

    label_btn = lv_label_create(btn);
    lv_label_set_text(label_btn, "Clicks: 0");
    lv_obj_set_style_text_color(label_btn, lv_color_hex(COLOR_SURFACE), LV_PART_MAIN);
    lv_obj_set_style_text_font(label_btn, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_center(label_btn);
}

static void create_fps_label(lv_obj_t *parent)
{
    label_fps = lv_label_create(parent);
    lv_label_set_text(label_fps, "FPS: --");
    lv_obj_set_style_text_color(label_fps, lv_color_hex(COLOR_TEXT_DIM), LV_PART_MAIN);
    lv_obj_set_style_text_font(label_fps, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_align(label_fps, LV_ALIGN_BOTTOM_LEFT, 8, -8);
}

/* -- Public API ------------------------------------------------- */

void ui_init(void)
{
    lv_obj_t *scr = lv_screen_active();

    lv_obj_set_style_bg_color(scr, lv_color_hex(COLOR_BG), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(scr, lv_color_hex(COLOR_GRAD_BG), 0);
    lv_obj_set_style_bg_grad_dir(scr, LV_GRAD_DIR_RADIAL, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, LV_PART_MAIN);

    create_title(scr);
    create_arc(scr);
    create_button(scr);
    create_fps_label(scr);
}

void ui_tick(uint32_t delta_ms)
{
    /* Animate arc: advance one step every 30 ms */
    arc_accum_ms += delta_ms;
    if (arc_accum_ms >= 30) {
        arc_accum_ms = 0;
        int val = lv_arc_get_value(arc);
        val = (val >= 100) ? 0 : val + 1;
        lv_arc_set_value(arc, val);

        char buf[16];
        snprintf(buf, sizeof(buf), "%d%%", val);
        lv_label_set_text(label_arc_val, buf);
    }

    /* FPS counter: update label every 1000 ms */
    fps_frames++;
    fps_accum_ms += delta_ms;
    if (fps_accum_ms >= 1000) {
        char buf[32];
        snprintf(buf, sizeof(buf), "FPS: %lu", fps_frames);
        lv_label_set_text(label_fps, buf);
        fps_frames   = 0;
        fps_accum_ms = 0;
    }
}