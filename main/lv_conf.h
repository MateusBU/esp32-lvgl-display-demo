/*
 * lv_conf.h -- LVGL configuration for CYD (ESP32-2432S028 / ST7789)
 * Place this file next to main.c so LVGL picks it up automatically.
 */

#ifndef LV_CONF_H
#define LV_CONF_H

#include <stdint.h>

/* Enable config (required by LVGL) */
#define LV_CONF_SKIP 0

/* -- Color -------------------------------------------------------- */
#define LV_COLOR_DEPTH          16   /* RGB565 */
/* NOTE: byte swap for ST7789 is handled via LV_COLOR_FORMAT_RGB565_SWAPPED
 * set on the display object in main.c -- LV_COLOR_16_SWAP no longer exists
 * in LVGL v9. */

/* -- Memory ------------------------------------------------------- */
#define LV_MEM_SIZE            (48U * 1024U)  /* 48 kB heap for LVGL */

/* -- HAL ---------------------------------------------------------- */
#define LV_TICK_CUSTOM          0   /* we use lv_tick_inc() manually */

/* -- Logging ------------------------------------------------------ */
#define LV_USE_LOG              1
#define LV_LOG_LEVEL            LV_LOG_LEVEL_WARN
#define LV_LOG_PRINTF           1

/* -- Fonts -------------------------------------------------------- */
#define LV_FONT_MONTSERRAT_14   1
#define LV_FONT_MONTSERRAT_20   1
#define LV_FONT_MONTSERRAT_24   1
#define LV_FONT_MONTSERRAT_32   1
#define LV_FONT_DEFAULT         &lv_font_montserrat_20

/* -- Widgets ------------------------------------------------------- */
#define LV_USE_ARC              1
#define LV_USE_BUTTON           1
#define LV_USE_LABEL            1
#define LV_USE_OBJ              1

/* -- Misc --------------------------------------------------------- */
#define LV_DRAW_BUF_STRIDE_ALIGN  1
#define LV_USE_PERF_MONITOR       0

#endif /* LV_CONF_H */