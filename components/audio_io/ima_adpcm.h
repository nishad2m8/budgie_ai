// SPDX-License-Identifier: Apache-2.0
//
// IMA ADPCM (4 bits per sample) used to keep recordings small in RAM on
// boards without PSRAM. Continuous stream, no block headers: the encoder and
// decoder start from the same zero state. Two samples per byte, low nibble first.
#pragma once

#include <stddef.h>
#include <stdint.h>

typedef struct {
    int32_t predictor;
    int8_t index;
} ima_adpcm_state_t;

static inline void ima_adpcm_reset(ima_adpcm_state_t *s)
{
    s->predictor = 0;
    s->index = 0;
}

/** Encode @p n samples into @p out starting at sample position @p pos (nibble index). */
void ima_adpcm_encode(ima_adpcm_state_t *s, const int16_t *pcm, size_t n, uint8_t *out, size_t pos);

/** Decode @p n samples starting at sample position @p pos of @p in. */
void ima_adpcm_decode(ima_adpcm_state_t *s, const uint8_t *in, size_t pos, int16_t *pcm, size_t n);
