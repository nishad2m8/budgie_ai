// SPDX-License-Identifier: Apache-2.0

#include "board.h"
#include "board_internal.h"
#include "board_pins.h"

#include "esp_check.h"
#include "esp_log.h"

static const char *TAG = "board";

static const board_info_t s_info = {
    .name = "M5Stack CoreS3 Lite",
    .lcd_h_res = BOARD_LCD_H_RES,
    .lcd_v_res = BOARD_LCD_V_RES,
    .has_battery = true,
    .can_power_off = true,
    .has_talk_button = false,         /* only PWR and RST: talk with the on-screen mic */
    .has_camera = true,
    .camera_h_res = BOARD_CAM_H_RES,
    .camera_v_res = BOARD_CAM_V_RES,
    /* 8 MB PSRAM: plain PCM, 16 kHz x 20 s = 640 KB */
    .audio_record_rate = 16000,
    .audio_max_record_ms = 20000,
    .audio_compress = false,
    .history_turns_max = 16,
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

    /* Rails first, then release the resets. Without either the screen stays
     * dark; keep going so logs still work. */
    esp_err_t err = board_pmic_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "AXP2101 init failed: %s", esp_err_to_name(err));
    }
    err = board_expander_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "AW9523B init failed: %s", esp_err_to_name(err));
    }
    ESP_LOGI(TAG, "%s ready", s_info.name);
    return ESP_OK;
}
