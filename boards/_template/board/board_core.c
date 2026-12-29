// SPDX-License-Identifier: Apache-2.0
//
// Template board: every function of board.h, board_audio.h and board_camera.h,
// stubbed.
// Replace the stubs one area at a time (display first). Splitting into
// board_display.c / board_audio.c / ... like the Waveshare C6 board is
// recommended once they grow.

#include "board.h"
#include "board_audio.h"
#include "board_camera.h"
#include "board_pins.h"

#include "esp_log.h"

static const char *TAG = "board";

static const board_info_t s_info = {
    .name = "Template board",
    .lcd_h_res = BOARD_LCD_H_RES,
    .lcd_v_res = BOARD_LCD_V_RES,
    .has_battery = false,
    .can_power_off = false,
    .has_talk_button = false,
    .has_camera = false,
    .audio_record_rate = 16000,
    .audio_max_record_ms = 20000,   /* with PSRAM; ~8000 + audio_compress without */
    .audio_compress = false,        /* true on boards without PSRAM */
    .history_turns_max = 16,        /* with PSRAM; ~4 without */
};

const board_info_t *board_get_info(void) { return &s_info; }

esp_err_t board_init(void)
{
    ESP_LOGW(TAG, "template board: nothing initialized");
    return ESP_OK;
}

/* Display: create the panel + touch, call lv_init(), create the lv_display_t,
 * start a task running lv_timer_handler() under the lock below. */
lv_display_t *board_display_start(void) { return NULL; }
bool board_display_lock(int timeout_ms) { return false; }
void board_display_unlock(void) {}
esp_err_t board_display_brightness_set(int percent) { return ESP_ERR_NOT_SUPPORTED; }

esp_err_t board_buttons_start(board_buttons_cb_t cb, void *user_ctx) { return ESP_ERR_NOT_SUPPORTED; }

esp_err_t board_power_read_battery(board_battery_t *out) { return ESP_ERR_NOT_SUPPORTED; }
esp_err_t board_power_off(void (*before_off)(void)) { return ESP_ERR_NOT_SUPPORTED; }

esp_err_t board_audio_init(void) { return ESP_ERR_NOT_SUPPORTED; }
esp_err_t board_audio_mic_open(uint32_t sample_rate, float gain_db) { return ESP_ERR_NOT_SUPPORTED; }
esp_err_t board_audio_mic_read(int16_t *pcm, size_t samples) { return ESP_ERR_NOT_SUPPORTED; }
void board_audio_mic_close(void) {}
esp_err_t board_audio_spk_open(uint32_t sample_rate, uint8_t volume) { return ESP_ERR_NOT_SUPPORTED; }
esp_err_t board_audio_spk_write(const int16_t *pcm, size_t samples) { return ESP_ERR_NOT_SUPPORTED; }
esp_err_t board_audio_spk_set_volume(uint8_t volume) { return ESP_ERR_NOT_SUPPORTED; }
void board_audio_spk_close(void) {}

/* Camera: set has_camera and camera_h_res / camera_v_res when these work */
esp_err_t board_camera_start(void) { return ESP_ERR_NOT_SUPPORTED; }
esp_err_t board_camera_read(uint16_t *rgb565) { return ESP_ERR_NOT_SUPPORTED; }
esp_err_t board_camera_encode_jpeg(const uint16_t *rgb565, uint8_t **jpeg, size_t *jpeg_len) { return ESP_ERR_NOT_SUPPORTED; }
void board_camera_stop(void) {}
