// SPDX-License-Identifier: Apache-2.0
//
// Board camera interface: a live RGB565 picture for the viewfinder and JPEG
// for the photo that is sent. Only used when board_info_t.has_camera is true;
// boards without a camera return ESP_ERR_NOT_SUPPORTED.
//
// Every frame is camera_h_res x camera_v_res pixels (board_info_t).
// Not thread-safe: one task calls all of these.
#pragma once

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Power up the sensor and start streaming. May take a few hundred ms. */
esp_err_t board_camera_start(void);

/** Wait for the next frame and copy it to @p rgb565 (LVGL byte order). */
esp_err_t board_camera_read(uint16_t *rgb565);

/** Encode a frame from board_camera_read(). Release @p jpeg with free(). */
esp_err_t board_camera_encode_jpeg(const uint16_t *rgb565, uint8_t **jpeg, size_t *jpeg_len);

void board_camera_stop(void);

#ifdef __cplusplus
}
#endif
