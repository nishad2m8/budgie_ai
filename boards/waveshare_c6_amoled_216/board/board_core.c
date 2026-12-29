// SPDX-License-Identifier: Apache-2.0

#include "board.h"
#include "board_camera.h"
#include "board_internal.h"
#include "board_pins.h"

#include "esp_check.h"
#include "esp_log.h"

static const char *TAG = "board";

static const board_info_t s_info = {
    .name = "Waveshare ESP32-C6-Touch-AMOLED-2.16",
    .lcd_h_res = BOARD_LCD_H_RES,
    .lcd_v_res = BOARD_LCD_V_RES,
    .has_battery = true,
    .can_power_off = true,
    .has_talk_button = true,          /* BOOT key */
    .has_camera = false,
    /* No PSRAM: recordings are kept as IMA ADPCM, 16 kHz x 8 s = 64 KB
     * (as PCM it would be 256 KB). audio_io shortens it if RAM is low. */
    .audio_record_rate = 16000,
    .audio_max_record_ms = 8000,
    .audio_compress = true,
    .history_turns_max = 4,
};

static i2c_master_bus_handle_t s_i2c;

const board_info_t *board_get_info(void)
{
    return &s_info;
}

i2c_master_bus_handle_t board_i2c_bus(void)
{
    return s_i2c;
}

esp_err_t board_init(void)
{
    if (s_i2c != NULL) {
        return ESP_OK;
    }
    const i2c_master_bus_config_t bus_cfg = {
        .i2c_port = BOARD_I2C_PORT,
        .sda_io_num = BOARD_I2C_SDA,
        .scl_io_num = BOARD_I2C_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    ESP_RETURN_ON_ERROR(i2c_new_master_bus(&bus_cfg, &s_i2c), TAG, "i2c bus");

    esp_err_t err = board_pmic_init();
    if (err != ESP_OK) {
        /* Without the PMIC the panel has no supply; keep going so logs still work */
        ESP_LOGE(TAG, "AXP2101 init failed: %s", esp_err_to_name(err));
    }
    ESP_LOGI(TAG, "%s ready", s_info.name);
    return ESP_OK;
}

/* No camera on this board (has_camera = false) */
esp_err_t board_camera_start(void) { return ESP_ERR_NOT_SUPPORTED; }
esp_err_t board_camera_read(uint16_t *rgb565) { return ESP_ERR_NOT_SUPPORTED; }
esp_err_t board_camera_encode_jpeg(const uint16_t *rgb565, uint8_t **jpeg, size_t *jpeg_len) { return ESP_ERR_NOT_SUPPORTED; }
void board_camera_stop(void) {}
