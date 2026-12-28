// SPDX-License-Identifier: Apache-2.0
//
// Board audio interface: mono 16-bit PCM in and out. The board hides codec
// chips, I2S slot layout (e.g. TDM) and amplifier pins.
//
// Half duplex: the caller (components/audio_io) never keeps the microphone
// and the speaker open at the same time, and serializes all calls.
#pragma once

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Create codec devices. Called once, after board_init(). */
esp_err_t board_audio_init(void);

esp_err_t board_audio_mic_open(uint32_t sample_rate, float gain_db);
/** Blocking read of exactly @p samples mono samples. */
esp_err_t board_audio_mic_read(int16_t *pcm, size_t samples);
void board_audio_mic_close(void);

esp_err_t board_audio_spk_open(uint32_t sample_rate, uint8_t volume);
/** Blocking write of @p samples mono samples. */
esp_err_t board_audio_spk_write(const int16_t *pcm, size_t samples);
esp_err_t board_audio_spk_set_volume(uint8_t volume);
void board_audio_spk_close(void);

#ifdef __cplusplus
}
#endif
