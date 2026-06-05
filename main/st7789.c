/*
 * ST7789 driver -- SPI + flush callback for LVGL
 * Hardware: ESP32-2432S028 (Cheap Yellow Display)
 */

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "st7789.h"

static const char *TAG = "ST7789";
static spi_device_handle_t spi;

/* -- ST7789 command set ----------------------------------------- */
#define ST_SWRESET    0x01
#define ST_SLPOUT     0x11
#define ST_DISPON     0x29
#define ST_CASET      0x2A
#define ST_PASET      0x2B
#define ST_RAMWR      0x2C
#define ST_MADCTL     0x36
#define ST_COLMOD     0x3A
#define ST_PORCTRL    0xB2
#define ST_GCTRL      0xB7
#define ST_VCOMS      0xBB
#define ST_LCMCTRL    0xC0
#define ST_VDVVRHEN   0xC2
#define ST_VRHS       0xC3
#define ST_VDVS       0xC4
#define ST_FRCTRL2    0xC6
#define ST_PWCTRL1    0xD0
#define ST_PVGAMCTRL  0xE0
#define ST_NVGAMCTRL  0xE1

/* -- SPI helpers ------------------------------------------------ */

static void send_cmd(uint8_t cmd)
{
    gpio_set_level(PIN_DC, 0);
    spi_transaction_t t = { .length = 8, .tx_buffer = &cmd };
    spi_device_polling_transmit(spi, &t);
}

static void send_data(const uint8_t *data, size_t len)
{
    if (!len) return;
    gpio_set_level(PIN_DC, 1);
    spi_transaction_t t = { .length = len * 8, .tx_buffer = data };
    spi_device_polling_transmit(spi, &t);
}

static void send_byte(uint8_t d) { send_data(&d, 1); }

/* -- Set active write window ------------------------------------ */

static void set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    uint8_t buf[4];

    send_cmd(ST_CASET);
    buf[0]=x0>>8; buf[1]=x0; buf[2]=x1>>8; buf[3]=x1;
    send_data(buf, 4);

    send_cmd(ST_PASET);
    buf[0]=y0>>8; buf[1]=y0; buf[2]=y1>>8; buf[3]=y1;
    send_data(buf, 4);

    send_cmd(ST_RAMWR);
}

/* -- Public: hardware initialization --------------------------- */

void st7789_init(void)
{
    /* Backlight -- force both possible pins HIGH */
    gpio_set_direction(PIN_BL_21, GPIO_MODE_OUTPUT); gpio_set_level(PIN_BL_21, 1);
    gpio_set_direction(PIN_BL_27, GPIO_MODE_OUTPUT); gpio_set_level(PIN_BL_27, 1);

    /* DC pin */
    gpio_config_t io = { .pin_bit_mask = (1ULL << PIN_DC), .mode = GPIO_MODE_OUTPUT };
    gpio_config(&io);

    /* SPI bus -- MISO enabled on GPIO12 so XPT2046 touch can share the bus */
    spi_bus_config_t bus = {
        .mosi_io_num    = PIN_MOSI,
        .miso_io_num    = 12,        /* shared with XPT2046 touch controller */
        .sclk_io_num    = PIN_SCK,
        .quadwp_io_num  = -1,
        .quadhd_io_num  = -1,
        .max_transfer_sz = DISP_W * DISP_H * 2,
    };
    spi_device_interface_config_t dev = {
        .clock_speed_hz = 40 * 1000 * 1000, /* 40 MHz */
        .mode           = 0,
        .spics_io_num   = PIN_CS,
        .queue_size     = 1,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &dev, &spi));

    /* Display register init sequence */
    send_cmd(ST_SWRESET);  vTaskDelay(pdMS_TO_TICKS(150));
    send_cmd(ST_SLPOUT);   vTaskDelay(pdMS_TO_TICKS(120));

    send_cmd(ST_COLMOD);   send_byte(0x55); /* 16-bit RGB565 */

    send_cmd(ST_PORCTRL);
    send_byte(0x0C); send_byte(0x0C); send_byte(0x00);
    send_byte(0x33); send_byte(0x33);

    send_cmd(ST_GCTRL);    send_byte(0x35);
    send_cmd(ST_VCOMS);    send_byte(0x19);
    send_cmd(ST_LCMCTRL);  send_byte(0x2C);
    send_cmd(ST_VDVVRHEN); send_byte(0x01);
    send_cmd(ST_VRHS);     send_byte(0x12);
    send_cmd(ST_VDVS);     send_byte(0x20);
    send_cmd(ST_FRCTRL2);  send_byte(0x0F); /* 60 Hz */
    send_cmd(ST_PWCTRL1);  send_byte(0xA4); send_byte(0xA1);

    /* Portrait orientation, RGB order */
    send_cmd(ST_MADCTL);   send_byte(0x00);

    send_cmd(ST_PVGAMCTRL);
    { uint8_t g[]={0xD0,0x04,0x0D,0x11,0x13,0x2B,0x3F,0x54,
                   0x4C,0x18,0x0D,0x0B,0x1F,0x23}; send_data(g,14); }
    send_cmd(ST_NVGAMCTRL);
    { uint8_t g[]={0xD0,0x04,0x0C,0x11,0x13,0x2C,0x3F,0x44,
                   0x51,0x2F,0x1F,0x1F,0x20,0x23}; send_data(g,14); }

    send_cmd(ST_DISPON);
    vTaskDelay(pdMS_TO_TICKS(100));

    ESP_LOGI(TAG, "ST7789 initialized (%dx%d)", DISP_W, DISP_H);
}

/* -- Public: LVGL flush callback -------------------------------- */
/*
 * LVGL calls this when a screen region has been rendered.
 * We set the window and DMA-transfer the pixel buffer to the display.
 * IMPORTANT: must call lv_display_flush_ready() when done.
 */
void st7789_flush(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
    uint16_t x0 = area->x1;
    uint16_t y0 = area->y1;
    uint16_t x1 = area->x2;
    uint16_t y1 = area->y2;
    uint32_t pixel_count = (x1 - x0 + 1) * (y1 - y0 + 1);

    set_window(x0, y0, x1, y1);

    gpio_set_level(PIN_DC, 1);
    spi_transaction_t t = {
        .length    = pixel_count * 16, /* bits */
        .tx_buffer = px_map,
    };
    spi_device_polling_transmit(spi, &t);

    /* Notify LVGL that flushing is complete */
    lv_display_flush_ready(disp);
}