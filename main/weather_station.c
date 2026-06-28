/*
 * weather_station.c
 *
 * All LVGL widget creation and animation logic lives here.
 * Nothing in this file touches hardware directly.
 */
/* ===========================
*          INCLUDES
* =========================== */
#include <stdio.h>
#include "weather_station.h"


#include "esp_log.h"
#include "lvgl.h"

static const char *TAG = "UI";
/* ===========================
 *           DEFINES
 * =========================== */
#define COLOR_PRIMARY_BG lv_color_hex(0x070809)
#define CLR_CARD lv_color_hex(0x161B22)
#define COLOR_PRIMARY_TEXT lv_color_hex(0xE3E3E3)
#define COLOR_SECOND_TEXT lv_color_hex(0x8B949E)

#define COLOR_CLOUDY_TEXT lv_color_hex(0xb3b3b3)
#define COLOR_RAINY_TEXT lv_color_hex(0x1CC1DE)
#define COLOR_SUNNY_TEXT lv_color_hex(0xffff00)
#define COLOR_CLEAR_NIGHT_TEXT lv_color_hex(0x7700ff)
#define COLOR_DEFAULT_WEATHER_TEXT lv_color_hex(0x97C459)

#define COLOR_CLOUDY lv_color_hex(0x4f4f4f)
#define COLOR_RAINY lv_color_hex(0x127382)
#define COLOR_SUNNY lv_color_hex(0x7a7a00)
#define COLOR_CLEAR_NIGHT lv_color_hex(0x270054)
#define COLOR_DEFAULT_WEATHER lv_color_hex(0x005e00)

#define dHEADER_HEIGHT_PX 20

/* ===========================
 *     LOCAL VARIABLES
 * =========================== */

/* ===========================
 *    LOCAL PROTOTYPES
 * =========================== */
static void weather_station_header(lv_obj_t *parent);
static void weather_station_main_temperature(lv_obj_t *parent);


static lv_obj_t *make_label(lv_obj_t *parent, const char *text, const lv_font_t *font, lv_color_t color, lv_text_align_t align);

/* ===========================
 *   GLOBAL FUNCTIONS
 * =========================== */
void weather_station_init(void)
{
    lv_obj_t *scr = lv_screen_active();

    lv_obj_set_style_bg_color(scr, COLOR_PRIMARY_BG, LV_PART_MAIN);

    weather_station_header(scr);
    weather_station_main_temperature(scr);
}

/* ===========================
 *   LOCAL FUNCTIONS
 * =========================== */
static void weather_station_header(lv_obj_t *parent) {

    lv_obj_t *header_panel = lv_obj_create(parent);
    lv_obj_set_size(header_panel, lv_pct(100), dHEADER_HEIGHT_PX); // 100% display width, 20px tall
    lv_obj_align(header_panel, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(header_panel, CLR_CARD, LV_PART_MAIN);
    lv_obj_set_style_pad_all(header_panel, 5, LV_PART_MAIN);
    lv_obj_set_style_border_width(header_panel, 0, LV_PART_MAIN);  // Remove a linha de borda padrão
    lv_obj_set_style_radius(header_panel, 0, LV_RADIUS_CIRCLE);
    lv_obj_set_flex_flow(header_panel, LV_FLEX_FLOW_ROW); // Elementos em linha
    lv_obj_set_flex_align(
        header_panel, 
        LV_FLEX_ALIGN_SPACE_BETWEEN, // Cidade na esquerda, Infos na direita
        LV_FLEX_ALIGN_CENTER,        // Centraliza verticalmente
        LV_FLEX_ALIGN_START
    );
    lv_obj_set_style_flex_cross_place(header_panel, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_PART_MAIN);

    lv_obj_clear_flag(header_panel, LV_OBJ_FLAG_SCROLLABLE);

    /*Header texts style*/
    static lv_style_t header_text_style;
    lv_style_init(&header_text_style);
    lv_style_set_text_color(&header_text_style, COLOR_PRIMARY_TEXT);
    lv_style_set_text_font(&header_text_style, &lv_font_montserrat_10);

    /*City*/
    lv_obj_t * city = lv_label_create(header_panel);
    lv_label_set_text(city, "Porto Alegre");
    lv_obj_add_style(city, &header_text_style, LV_PART_MAIN);

    /*Additional Infos Container*/
    lv_obj_t * add_info_cont = lv_obj_create(header_panel);
    lv_obj_set_size(add_info_cont, LV_SIZE_CONTENT, LV_SIZE_CONTENT); // Tamanho automático
    lv_obj_set_style_pad_all(add_info_cont, 0, LV_PART_MAIN);         // Remove margens internas
    lv_obj_set_style_border_width(add_info_cont, 0, LV_PART_MAIN);    // Remove borda externa
    lv_obj_set_style_bg_opa(add_info_cont, LV_OPA_TRANSP, LV_PART_MAIN); // Fundo transparente
    lv_obj_clear_flag(add_info_cont, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(add_info_cont, LV_FLEX_FLOW_ROW); // Itens lado a lado (em linha)
    lv_obj_set_flex_align(
        add_info_cont, 
        LV_FLEX_ALIGN_START,  // Alinhamento principal (pode usar SPACE_BETWEEN ou colocar um gap)
        LV_FLEX_ALIGN_CENTER, // Centraliza verticalmente os itens internos
        LV_FLEX_ALIGN_START
    );
    lv_obj_set_style_flex_cross_place(add_info_cont, LV_FLEX_ALIGN_SPACE_AROUND, LV_PART_MAIN);

    /*Wi-Fi icon*/
    lv_obj_t * wifi_icon = lv_label_create(add_info_cont);
    lv_label_set_text(wifi_icon, LV_SYMBOL_WIFI);
    lv_obj_add_style(wifi_icon, &header_text_style, LV_PART_MAIN);

    /*Time*/
    lv_obj_t * time = lv_label_create(add_info_cont);
    lv_label_set_text(time, "15:38");
    lv_obj_add_style(time, &header_text_style, LV_PART_MAIN);
}

static void weather_station_main_temperature(lv_obj_t *parent) {

    lv_obj_t * container_temperature = lv_obj_create(parent);
    lv_obj_set_size(container_temperature, lv_pct(100), 120);
    lv_obj_align(container_temperature, LV_ALIGN_TOP_MID, 0, dHEADER_HEIGHT_PX);
    lv_obj_set_style_bg_opa(container_temperature, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(container_temperature, 5, 0);
    lv_obj_set_style_pad_all(container_temperature, 5, LV_PART_MAIN);
    lv_obj_clear_flag(container_temperature, LV_OBJ_FLAG_SCROLLABLE);

    /*Temperature*/
    lv_obj_t *label_temp = lv_label_create(container_temperature);
    lv_label_set_text(label_temp, "22°C");
    lv_obj_set_style_text_font(label_temp, &lv_font_montserrat_46, LV_PART_MAIN);
    lv_obj_set_style_text_color(label_temp, COLOR_PRIMARY_TEXT, 0);
    lv_obj_set_style_text_align(label_temp, LV_TEXT_ALIGN_LEFT, 0);
    lv_obj_set_style_bg_opa(label_temp, LV_OPA_TRANSP, 0);
    lv_obj_align(label_temp, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t *badge = lv_obj_create(container_temperature);
    lv_obj_set_size(badge, 72, 20);
    lv_obj_align(badge, LV_ALIGN_TOP_LEFT, 0, 50);
    lv_obj_set_style_bg_color(badge, COLOR_DEFAULT_WEATHER, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(badge, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_color(badge, COLOR_DEFAULT_WEATHER_TEXT, LV_PART_MAIN);
    lv_obj_set_style_border_width(badge, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(badge, 4, LV_PART_MAIN);
    lv_obj_set_style_pad_all(badge, 0, LV_PART_MAIN);
    lv_obj_clear_flag(badge, LV_OBJ_FLAG_SCROLLABLE);


    lv_obj_t *label_condition = lv_label_create(badge);
    lv_label_set_text(label_condition, "CLEAR NIGHT");
    lv_obj_set_style_text_font(label_condition, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_obj_set_style_text_color(label_condition, COLOR_DEFAULT_WEATHER_TEXT, 0);
    lv_obj_set_style_text_align(label_condition, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_bg_opa(label_condition, LV_OPA_TRANSP, 0);
    lv_obj_align(label_condition, LV_ALIGN_CENTER, 0, 0);
}



// static lv_obj_t *make_label(lv_obj_t *parent, const char *text, const lv_font_t *font, lv_color_t color, lv_text_align_t align){
//     lv_obj_t *lbl = lv_label_create(parent);
//     lv_label_set_text(lbl, text);
//     lv_obj_set_style_text_font(lbl, font, 0);
//     lv_obj_set_style_text_color(lbl, color, 0);
//     lv_obj_set_style_text_align(lbl, align, 0);
//     lv_obj_set_style_bg_opa(lbl, LV_OPA_TRANSP, 0);
//     return lbl;
// }