// SPDX-License-Identifier: Apache-2.0
//
// 480x480 QSPI AMOLED (SH8601 command set) + CST9217 touch, driven by a small
// LVGL 9 port: two partial DMA buffers in internal RAM (no PSRAM on the C6),
// one LVGL task, a recursive mutex as the LVGL lock.

#include "board.h"
#include "board_internal.h"
#include "board_pins.h"

#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_sh8601.h"
#include "esp_lcd_touch_cst9217.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

static const char *TAG = "board_display";

#define LCD_PCLK_HZ        (40 * 1000 * 1000)
#define LCD_BUF_LINES      24              /* 2 x 23 KB */
#define LVGL_TASK_STACK    (8 * 1024)
#define LVGL_TASK_PRIO     4
#define LVGL_MAX_DELAY_MS  30
#define LVGL_MIN_DELAY_MS  2

/* Waveshare ESP-IDF example init sequence for this 480x480 panel */
static const sh8601_lcd_init_cmd_t s_init_cmds[] = {
    {0x11, (uint8_t[]){0x00}, 0, 600},
    {0xFE, (uint8_t[]){0x20}, 1, 0},
    {0x19, (uint8_t[]){0x10}, 1, 0},
    {0x1C, (uint8_t[]){0xA0}, 1, 0},
    {0xFE, (uint8_t[]){0x00}, 1, 0},
    {0xC4, (uint8_t[]){0x80}, 1, 0},
    {0x3A, (uint8_t[]){0x55}, 1, 0},
    {0x35, (uint8_t[]){0x00}, 1, 0},
    {0x36, (uint8_t[]){0x30}, 1, 0},
    {0x53, (uint8_t[]){0x20}, 1, 0},
    {0x51, (uint8_t[]){0x00}, 1, 0},       /* dark until the app sets brightness */
    {0x63, (uint8_t[]){0xFF}, 1, 0},
    {0x2A, (uint8_t[]){0x00, 0x00, 0x01, 0xDF}, 4, 0},
    {0x2B, (uint8_t[]){0x00, 0x00, 0x01, 0xDF}, 4, 0},
    {0x29, (uint8_t[]){0x00}, 0, 100},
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

/* The controller needs even start and odd end coordinates */
static void rounder_cb(lv_event_t *e)
{
    lv_area_t *a = lv_event_get_param(e);
    a->x1 &= ~1;
    a->y1 &= ~1;
    a->x2 |= 1;
    a->y2 |= 1;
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
    const spi_bus_config_t bus = {
        .sclk_io_num = BOARD_LCD_PCLK,
        .data0_io_num = BOARD_LCD_D0,
        .data1_io_num = BOARD_LCD_D1,
        .data2_io_num = BOARD_LCD_D2,
        .data3_io_num = BOARD_LCD_D3,
        .max_transfer_sz = BOARD_LCD_H_RES * LCD_BUF_LINES * sizeof(uint16_t),
    };
    ESP_RETURN_ON_ERROR(spi_bus_initialize(BOARD_LCD_SPI_HOST, &bus, SPI_DMA_CH_AUTO), TAG, "spi bus");

    esp_lcd_panel_io_spi_config_t io_cfg = SH8601_PANEL_IO_QSPI_CONFIG(BOARD_LCD_CS, on_color_done, NULL);
    io_cfg.pclk_hz = LCD_PCLK_HZ;
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)BOARD_LCD_SPI_HOST, &io_cfg, &s_disp.io),
                        TAG, "panel io");

    const sh8601_vendor_config_t vendor = {
        .init_cmds = s_init_cmds,
        .init_cmds_size = sizeof(s_init_cmds) / sizeof(s_init_cmds[0]),
        .flags.use_qspi_interface = 1,
    };
    const esp_lcd_panel_dev_config_t panel_cfg = {
        .reset_gpio_num = BOARD_LCD_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = 16,
        .vendor_config = (void *)&vendor,
    };
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_sh8601(s_disp.io, &panel_cfg, &s_disp.panel), TAG, "panel");

    /* No reset pin: power-cycle the panel through ALDO3 */
    board_pmic_set_aldo3(true);
    vTaskDelay(pdMS_TO_TICKS(100));
    board_pmic_set_aldo3(false);
    vTaskDelay(pdMS_TO_TICKS(100));
    board_pmic_set_aldo3(true);
    vTaskDelay(pdMS_TO_TICKS(100));

    ESP_RETURN_ON_ERROR(esp_lcd_panel_init(s_disp.panel), TAG, "panel init");
    return esp_lcd_panel_disp_on_off(s_disp.panel, true);
}

static esp_err_t touch_init(void)
{
    const esp_lcd_touch_config_t cfg = {
        .x_max = BOARD_LCD_H_RES,
        .y_max = BOARD_LCD_V_RES,
        .rst_gpio_num = BOARD_TP_RST,
        .int_gpio_num = BOARD_TP_INT,
        .levels = { .reset = 0, .interrupt = 0 },
        .flags = { .swap_xy = 1, .mirror_x = 0, .mirror_y = 1 },
    };
    esp_lcd_panel_io_handle_t tp_io = NULL;
    esp_lcd_panel_io_i2c_config_t tp_io_cfg = ESP_LCD_TOUCH_IO_I2C_CST9217_CONFIG();
    tp_io_cfg.scl_speed_hz = 400000;
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_i2c(board_i2c_bus(), &tp_io_cfg, &tp_io), TAG, "touch io");
    return esp_lcd_touch_new_i2c_cst9217(tp_io, &cfg, &s_disp.touch);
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
    lv_display_add_event_cb(disp, rounder_cb, LV_EVENT_INVALIDATE_AREA, NULL);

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
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    const uint8_t level = (uint8_t)(percent * 255 / 100);
    const int cmd = (0x02 << 24) | (0x51 << 8);   /* QSPI "write command" + WRDISBV */
    return esp_lcd_panel_io_tx_param(s_disp.io, cmd, &level, 1);
}
