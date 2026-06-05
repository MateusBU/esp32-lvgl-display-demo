/*
 * touch.c
 *
 * XPT2046 resistive touch controller driver.
 *
 * The XPT2046 shares SPI2 with the ST7789 display.
 * We add it as a second device on the same bus so ESP-IDF manages
 * the CS lines and bus arbitration automatically.
 *
 * Coordinate mapping:
 *   The XPT2046 returns 12-bit ADC values (0-4095).
 *   These are mapped to display pixels (0-239, 0-319) using
 *   empirical min/max calibration values -- adjust if needed.
 */

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "lvgl.h"

#include "touch.h"
#include "st7789.h"   /* for SPI2_HOST and DISP_W / DISP_H */

static const char *TAG = "TOUCH";

/* -- XPT2046 SPI commands --------------------------------------- */
#define XPT_CMD_X   0xD0   /* measure X position */
#define XPT_CMD_Y   0x90   /* measure Y position */

/* -- Calibration (raw ADC -> pixels) ---------------------------- */
/*
 * These values are typical for the CYD panel.
 * If touch feels offset, read raw values at each corner and update.
 */
#define CAL_X_MIN   200
#define CAL_X_MAX  3900
#define CAL_Y_MIN   200
#define CAL_Y_MAX  3900

/* -- Number of samples averaged per read ----------------------- */
#define SAMPLE_COUNT  5

static spi_device_handle_t touch_spi;

/* -- Low-level SPI transfer ------------------------------------- */

/*
 * Send one XPT2046 command and return the 12-bit ADC result.
 * The XPT2046 protocol: send 1 command byte, receive 2 bytes back.
 * Result is in bits [14:3] of the 16-bit response (right-shift by 3).
 */
static uint16_t xpt_read_raw(uint8_t cmd)
{
    uint8_t tx[3] = { cmd, 0x00, 0x00 };
    uint8_t rx[3] = { 0 };

    spi_transaction_t t = {
        .length    = 24,      /* 3 bytes ?? 8 bits */
        .tx_buffer = tx,
        .rx_buffer = rx,
    };
    spi_device_polling_transmit(touch_spi, &t);

    /* Combine the two response bytes and extract 12-bit value */
    uint16_t raw = ((rx[1] << 8) | rx[2]) >> 3;
    return raw;
}

/* -- Map ADC value to display coordinate ----------------------- */

static int16_t map_range(int32_t val, int32_t in_min, int32_t in_max,
                         int32_t out_min, int32_t out_max)
{
    int32_t result = (val - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
    if (result < out_min) result = out_min;
    if (result > out_max) result = out_max;
    return (int16_t)result;
}

/* -- LVGL input device read callback --------------------------- */

static void lvgl_touch_read_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;

    int16_t x, y;
    bool pressed = touch_read(&x, &y);
    data->state   = pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
    data->point.x = x;
    data->point.y = y;
}

/* -- Public API ------------------------------------------------- */

void touch_init(void)
{
    /* IRQ pin -- input, no pull (XPT2046 drives it LOW on touch) */
    gpio_config_t irq_cfg = {
        .pin_bit_mask = (1ULL << PIN_TOUCH_IRQ),
        .mode         = GPIO_MODE_INPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    gpio_config(&irq_cfg);

    /*
     * Add XPT2046 as a second device on SPI2.
     * Clock: 2 MHz (XPT2046 max is 2.5 MHz).
     * Mode 0 -- CPOL=0, CPHA=0.
     * MISO must be wired (GPIO 12) for this to work.
     */
    spi_device_interface_config_t dev = {
        .clock_speed_hz = 2 * 1000 * 1000,
        .mode           = 0,
        .spics_io_num   = PIN_TOUCH_CS,
        .queue_size     = 1,
    };
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &dev, &touch_spi));

    ESP_LOGI(TAG, "XPT2046 initialized (CS=GPIO%d, IRQ=GPIO%d)",
             PIN_TOUCH_CS, PIN_TOUCH_IRQ);
}

void touch_register_lvgl(void)
{
    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, lvgl_touch_read_cb);

    ESP_LOGI(TAG, "LVGL touch indev registered");
}

bool touch_read(int16_t *x, int16_t *y)
{
    /* Fast IRQ check -- avoids SPI traffic when not touched */
    if (gpio_get_level(PIN_TOUCH_IRQ) != 0) {
        *x = 0;
        *y = 0;
        return false;
    }

    /* Average multiple samples to reduce noise */
    int32_t sum_x = 0, sum_y = 0;
    for (int i = 0; i < SAMPLE_COUNT; i++) {
        sum_x += xpt_read_raw(XPT_CMD_X);
        sum_y += xpt_read_raw(XPT_CMD_Y);
    }
    int32_t raw_x = sum_x / SAMPLE_COUNT;
    int32_t raw_y = sum_y / SAMPLE_COUNT;

    /* Map raw ADC values to display coordinates */
    *y = map_range(raw_x, CAL_X_MIN, CAL_X_MAX, 0, DISP_H - 1);
    *x = map_range(raw_y, CAL_Y_MIN, CAL_Y_MAX, 0, DISP_W - 1);

    return true;
}