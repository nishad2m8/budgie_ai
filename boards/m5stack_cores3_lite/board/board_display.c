// SPDX-License-Identifier: Apache-2.0
//
// 320x240 SPI LCD (ILI9342C or ILI9342E) + FT6336U touch, driven by a small
// LVGL 9 port: two partial DMA buffers in internal RAM (faster than PSRAM),
// one LVGL task, a recursive mutex as the LVGL lock.
//
// M5Stack changed the LCD controller in August 2026. Both versions share the
// pins but need different power/gamma settings; board_lcd_id.c asks the
// controller which one it is.

#include "board.h"
#include "board_internal.h"
#include "board_pins.h"

#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_heap_caps.h"
#include "esp_lcd_ili9341.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_touch_ft5x06.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

static const char *TAG = "board_display";

#define LCD_PCLK_HZ        (40 * 1000 * 1000)
#define LCD_BUF_LINES      24              /* 2 x 15 KB */
#define LVGL_TASK_STACK    (8 * 1024)
#define LVGL_TASK_PRIO     4
#define LVGL_MAX_DELAY_MS  30
#define LVGL_MIN_DELAY_MS  2

#define FT6336_BOOT_MS     300             /* reset to first answer on I2C */
#define FT6336_POLL_MS     10

/* Power, VCOM and gamma values from M5GFX (MIT, Copyright (c) M5Stack),
 * Panel_ILI9342 and Panel_ILI9342E. The defaults of the esp_lcd_ili9341 driver
 * are for another chip and look washed out. */
static const ili9341_lcd_init_cmd_t s_ili9342c_cmds[] = {
    {0xC8, (uint8_t[]){0xFF, 0x93, 0x42}, 3, 0},       /* unlock the extended commands */
    {0xC0, (uint8_t[]){0x12, 0x12}, 2, 0},
    {0xC1, (uint8_t[]){0x03}, 1, 0},
    {0xC5, (uint8_t[]){0xF2}, 1, 0},
    {0xB0, (uint8_t[]){0xE0}, 1, 0},
    {0xF6, (uint8_t[]){0x01, 0x00, 0x00}, 3, 0},
    {0xE0, (uint8_t[]){0x00, 0x0C, 0x11, 0x04, 0x11, 0x08, 0x37, 0x89,
                       0x4C, 0x06, 0x0C, 0x0A, 0x2E, 0x34, 0x0F}, 15, 0},
    {0xE1, (uint8_t[]){0x00, 0x0B, 0x11, 0x05, 0x13, 0x09, 0x33, 0x67,
                       0x48, 0x07, 0x0E, 0x0B, 0x2E, 0x33, 0x0F}, 15, 0},
    {0xB6, (uint8_t[]){0x08, 0x82, 0x1D, 0x04}, 4, 0},
};

static const ili9341_lcd_init_cmd_t s_ili9342e_cmds[] = {
    {0xDD, (uint8_t[]){0x01}, 1, 0},       /* unlock the extended commands */
    {0xD5, (uint8_t[]){0x00}, 1, 0},
    {0xB1, (uint8_t[]){0x22}, 1, 0},
    {0xC8, (uint8_t[]){0x38}, 1, 0},
    {0xCB, (uint8_t[]){0x1C}, 1, 0},
    {0xC9, (uint8_t[]){0x1A}, 1, 0},
    {0xCA, (uint8_t[]){0x1A}, 1, 0},
    {0xB7, (uint8_t[]){0x5A, 0x41, 0x11, 0x19}, 4, 0},
    {0xE4, (uint8_t[]){0x04, 0x08, 0x11, 0x06, 0x12, 0x07, 0x3A, 0x76,
                       0x47, 0x07, 0x0F, 0x0A, 0x11, 0x19, 0x05}, 15, 0},
    {0xE5, (uint8_t[]){0x02, 0x03, 0x07, 0x06, 0x12, 0x07, 0x36, 0x5F,
                       0x48, 0x06, 0x10, 0x0C, 0x16, 0x14, 0x09}, 15, 0},
};

static struct {
    esp_lcd_panel_io_handle_t io;
    esp_lcd_panel_handle_t panel;
    esp_lcd_touch_handle_t touch;
    lv_display_t *disp;
    SemaphoreHandle_t lock;
} s_disp;

/* ---------- LVGL callbacks ---------- */

static bool on_color_done(esp_lcd_panel_io_handle_t io, esp_lcd_panel_io_event_data_t *edata, void *ctx)
{
    lv_display_flush_ready((lv_display_t *)ctx);
    return false;
}

static void flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px)
{
    lv_draw_sw_rgb565_swap(px, lv_area_get_size(area));   /* panel expects big-endian RGB565 */
    esp_lcd_panel_draw_bitmap(s_disp.panel, area->x1, area->y1, area->x2 + 1, area->y2 + 1, px);
}

static void touch_read_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
    esp_lcd_touch_point_data_t point = { 0 };
    uint8_t n = 0;
    esp_lcd_touch_read_data(s_disp.touch);
    if (esp_lcd_touch_get_data(s_disp.touch, &point, &n, 1) == ESP_OK && n > 0) {
        data->point.x = point.x;
        data->point.y = point.y;
        data->state = LV_INDEV_STATE_PRESSED;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

static uint32_t tick_cb(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000);
}

static void lvgl_task(void *arg)
{
    for (;;) {
        uint32_t wait = LVGL_MAX_DELAY_MS;
        if (board_display_lock(-1)) {
            wait = lv_timer_handler();
            board_display_unlock();
        }
        if (wait > LVGL_MAX_DELAY_MS) wait = LVGL_MAX_DELAY_MS;
        if (wait < LVGL_MIN_DELAY_MS) wait = LVGL_MIN_DELAY_MS;
        vTaskDelay(pdMS_TO_TICKS(wait));
    }
}

/* ---------- Hardware ---------- */

static esp_err_t panel_init(void)
{
    /* The microSD slot shares the bus, and its MISO is the LCD's D/C line */
    const gpio_config_t sd_cs = {
        .pin_bit_mask = 1ULL << BOARD_SD_CS,
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_set_level(BOARD_SD_CS, 1);
    ESP_RETURN_ON_ERROR(gpio_config(&sd_cs), TAG, "sd cs");

    const board_lcd_chip_t chip = board_lcd_identify();    /* unknown counts as the ILI9342C */

    const spi_bus_config_t bus = {
        .sclk_io_num = BOARD_LCD_PCLK,
        .mosi_io_num = BOARD_LCD_MOSI,
        .miso_io_num = GPIO_NUM_NC,
        .quadwp_io_num = GPIO_NUM_NC,
        .quadhd_io_num = GPIO_NUM_NC,
        .max_transfer_sz = BOARD_LCD_H_RES * LCD_BUF_LINES * sizeof(uint16_t),
    };
    ESP_RETURN_ON_ERROR(spi_bus_initialize(BOARD_LCD_SPI_HOST, &bus, SPI_DMA_CH_AUTO), TAG, "spi bus");

    const esp_lcd_panel_io_spi_config_t io_cfg = {
        .cs_gpio_num = BOARD_LCD_CS,
        .dc_gpio_num = BOARD_LCD_DC,
        .spi_mode = 0,
        .pclk_hz = LCD_PCLK_HZ,
        .trans_queue_depth = 10,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
    };
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)BOARD_LCD_SPI_HOST, &io_cfg, &s_disp.io),
                        TAG, "panel io");

    const ili9341_vendor_config_t ili9342c = {
        .init_cmds = s_ili9342c_cmds,
        .init_cmds_size = sizeof(s_ili9342c_cmds) / sizeof(s_ili9342c_cmds[0]),
    };
    const ili9341_vendor_config_t ili9342e = {
        .init_cmds = s_ili9342e_cmds,
        .init_cmds_size = sizeof(s_ili9342e_cmds) / sizeof(s_ili9342e_cmds[0]),
    };
    const esp_lcd_panel_dev_config_t panel_cfg = {
        .reset_gpio_num = GPIO_NUM_NC,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR,
        .bits_per_pixel = 16,
        .vendor_config = (void *)(chip == BOARD_LCD_ILI9342E ? &ili9342e : &ili9342c),
    };
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_ili9341(s_disp.io, &panel_cfg, &s_disp.panel), TAG, "panel");

    ESP_RETURN_ON_ERROR(board_expander_reset_lcd(), TAG, "panel reset");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_init(s_disp.panel), TAG, "panel init");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_invert_color(s_disp.panel, true), TAG, "invert");
    /* The backlight stays off until the app sets the brightness */
    return esp_lcd_panel_disp_on_off(s_disp.panel, true);
}

static esp_err_t touch_init(void)
{
    const esp_lcd_touch_config_t cfg = {
        .x_max = BOARD_LCD_H_RES,
        .y_max = BOARD_LCD_V_RES,
        .rst_gpio_num = GPIO_NUM_NC,
        .int_gpio_num = GPIO_NUM_NC,
    };
    for (int waited = 0; waited < FT6336_BOOT_MS; waited += FT6336_POLL_MS) {
        if (i2c_master_probe(board_i2c_bus(), BOARD_FT6336_ADDR, 20) == ESP_OK) {
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(FT6336_POLL_MS));
    }
    esp_lcd_panel_io_handle_t tp_io = NULL;
    esp_lcd_panel_io_i2c_config_t tp_io_cfg = ESP_LCD_TOUCH_IO_I2C_FT5x06_CONFIG();
    tp_io_cfg.scl_speed_hz = 400000;
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_i2c(board_i2c_bus(), &tp_io_cfg, &tp_io), TAG, "touch io");
    return esp_lcd_touch_new_i2c_ft5x06(tp_io, &cfg, &s_disp.touch);
}

/* ---------- Board API ---------- */

lv_display_t *board_display_start(void)
{
    if (s_disp.disp != NULL) {
        return s_disp.disp;
    }
    s_disp.lock = xSemaphoreCreateRecursiveMutex();
    if (s_disp.lock == NULL || panel_init() != ESP_OK) {
        ESP_LOGE(TAG, "panel start failed");
        return NULL;
    }
    esp_err_t terr = touch_init();
    if (terr != ESP_OK) {
        ESP_LOGW(TAG, "touch unavailable: %s", esp_err_to_name(terr));
    }

    lv_init();
    lv_tick_set_cb(tick_cb);

    const size_t buf_bytes = BOARD_LCD_H_RES * LCD_BUF_LINES * sizeof(uint16_t);
    void *buf1 = heap_caps_malloc(buf_bytes, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    void *buf2 = heap_caps_malloc(buf_bytes, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (buf1 == NULL || buf2 == NULL) {
        ESP_LOGE(TAG, "no memory for draw buffers");
        free(buf1);
        free(buf2);
        return NULL;
    }

    lv_display_t *disp = lv_display_create(BOARD_LCD_H_RES, BOARD_LCD_V_RES);
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(disp, buf1, buf2, buf_bytes, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(disp, flush_cb);

    /* The done callback needs the display; register it now that it exists */
    const esp_lcd_panel_io_callbacks_t cbs = { .on_color_trans_done = on_color_done };
    esp_lcd_panel_io_register_event_callbacks(s_disp.io, &cbs, disp);

    if (s_disp.touch != NULL) {
        lv_indev_t *indev = lv_indev_create();
        lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
        lv_indev_set_read_cb(indev, touch_read_cb);
        lv_indev_set_display(indev, disp);
    }
    s_disp.disp = disp;

    if (xTaskCreate(lvgl_task, "lvgl", LVGL_TASK_STACK, NULL, LVGL_TASK_PRIO, NULL) != pdPASS) {
        ESP_LOGE(TAG, "lvgl task");
        return NULL;
    }
    ESP_LOGI(TAG, "display ready (%u lines x2, free heap %u)", LCD_BUF_LINES,
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
    return disp;
}

bool board_display_lock(int timeout_ms)
{
    if (s_disp.lock == NULL) {
        return false;
    }
    const TickType_t ticks = timeout_ms < 0 ? portMAX_DELAY : pdMS_TO_TICKS(timeout_ms);
    return xSemaphoreTakeRecursive(s_disp.lock, ticks) == pdTRUE;
}

void board_display_unlock(void)
{
    if (s_disp.lock != NULL) {
        xSemaphoreGiveRecursive(s_disp.lock);
    }
}

esp_err_t board_display_brightness_set(int percent)
{
    ESP_RETURN_ON_FALSE(s_disp.io != NULL, ESP_ERR_INVALID_STATE, TAG, "no panel");
    return board_pmic_set_backlight(percent);
}
