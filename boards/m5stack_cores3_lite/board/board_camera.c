// SPDX-License-Identifier: Apache-2.0
//
// GC0308 camera (0.3 MP) through esp32-camera, streaming 320x240 RGB565 into
// PSRAM. The sensor has no JPEG encoder, so photos are encoded in software.
// It has its own oscillator and is configured over the shared I2C bus. Its
// supplies stay on (board_power.c): an unpowered sensor could load that bus.

#include "board_camera.h"
#include "board_pins.h"

#include <stdbool.h>
#include <stdlib.h>
#include "esp_camera.h"
#include "esp_check.h"
#include "esp_log.h"

static const char *TAG = "board_camera";

#define CAM_OSC_HZ         20000000    /* on-board oscillator */
#define CAM_FRAME_BUFFERS  2
#define JPEG_QUALITY       85

static bool s_running;

esp_err_t board_camera_start(void)
{
    if (s_running) {
        return ESP_OK;
    }
    const camera_config_t cfg = {
        .pin_pwdn = -1,
        .pin_reset = -1,                       /* on the IO expander, released at boot */
        .pin_xclk = -1,
        .pin_sccb_sda = -1,                    /* use the bus board_core.c created */
        .pin_sccb_scl = -1,
        .sccb_i2c_port = BOARD_I2C_PORT,
        .pin_d0 = BOARD_CAM_D0,
        .pin_d1 = BOARD_CAM_D1,
        .pin_d2 = BOARD_CAM_D2,
        .pin_d3 = BOARD_CAM_D3,
        .pin_d4 = BOARD_CAM_D4,
        .pin_d5 = BOARD_CAM_D5,
        .pin_d6 = BOARD_CAM_D6,
        .pin_d7 = BOARD_CAM_D7,
        .pin_vsync = BOARD_CAM_VSYNC,
        .pin_href = BOARD_CAM_HREF,
        .pin_pclk = BOARD_CAM_PCLK,
        .xclk_freq_hz = CAM_OSC_HZ,
        .pixel_format = PIXFORMAT_RGB565,
        .frame_size = FRAMESIZE_QVGA,
        .fb_count = CAM_FRAME_BUFFERS,
        .fb_location = CAMERA_FB_IN_PSRAM,
        .grab_mode = CAMERA_GRAB_LATEST,
    };
    ESP_RETURN_ON_ERROR(esp_camera_init(&cfg), TAG, "start");
    s_running = true;
    return ESP_OK;
}

esp_err_t board_camera_read(uint16_t *rgb565)
{
    ESP_RETURN_ON_FALSE(rgb565 != NULL, ESP_ERR_INVALID_ARG, TAG, "rgb565 is null");
    ESP_RETURN_ON_FALSE(s_running, ESP_ERR_INVALID_STATE, TAG, "not started");
    camera_fb_t *fb = esp_camera_fb_get();
    ESP_RETURN_ON_FALSE(fb != NULL, ESP_ERR_TIMEOUT, TAG, "no frame");

    const size_t pixels = BOARD_CAM_H_RES * BOARD_CAM_V_RES;
    const bool complete = fb->len >= pixels * sizeof(uint16_t);
    if (complete) {
        const uint16_t *src = (const uint16_t *)fb->buf;
        for (size_t i = 0; i < pixels; i++) {
            rgb565[i] = __builtin_bswap16(src[i]);   /* the sensor sends the high byte first */
        }
    }
    esp_camera_fb_return(fb);
    return complete ? ESP_OK : ESP_ERR_INVALID_SIZE;
}

esp_err_t board_camera_encode_jpeg(const uint16_t *rgb565, uint8_t **jpeg, size_t *jpeg_len)
{
    ESP_RETURN_ON_FALSE(rgb565 != NULL && jpeg != NULL && jpeg_len != NULL, ESP_ERR_INVALID_ARG, TAG, "bad args");
    jpgSetRgb565BE(false);                     /* board_camera_read() already swapped the bytes */
    uint8_t *out = NULL;
    size_t len = 0;
    ESP_RETURN_ON_FALSE(fmt2jpg((uint8_t *)rgb565, BOARD_CAM_H_RES * BOARD_CAM_V_RES * sizeof(uint16_t),
                                BOARD_CAM_H_RES, BOARD_CAM_V_RES, PIXFORMAT_RGB565, JPEG_QUALITY, &out, &len),
                        ESP_FAIL, TAG, "jpeg");
    uint8_t *fit = realloc(out, len);          /* the encoder allocates 128 KB */
    *jpeg = fit != NULL ? fit : out;
    *jpeg_len = len;
    return ESP_OK;
}

void board_camera_stop(void)
{
    if (s_running) {
        esp_camera_deinit();
        s_running = false;
    }
}
