// SPDX-License-Identifier: Apache-2.0

#include "ima_adpcm.h"

static const int16_t s_step[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45,
    50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230,
    253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963,
    1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327,
    3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487,
    12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767,
};

static const int8_t s_index_adj[16] = {
    -1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8,
};

/* Shared by encoder and decoder so both track the exact same state */
static int16_t step_state(ima_adpcm_state_t *s, uint8_t code)
{
    const int step = s_step[s->index];
    int diff = step >> 3;
    if (code & 4) diff += step;
    if (code & 2) diff += step >> 1;
    if (code & 1) diff += step >> 2;
    s->predictor += (code & 8) ? -diff : diff;
    if (s->predictor > 32767) s->predictor = 32767;
    if (s->predictor < -32768) s->predictor = -32768;
    s->index += s_index_adj[code];
    if (s->index < 0) s->index = 0;
    if (s->index > 88) s->index = 88;
    return (int16_t)s->predictor;
}

void ima_adpcm_encode(ima_adpcm_state_t *s, const int16_t *pcm, size_t n, uint8_t *out, size_t pos)
{
    for (size_t i = 0; i < n; i++, pos++) {
        const int step = s_step[s->index];
        int diff = pcm[i] - s->predictor;
        uint8_t code = 0;
        if (diff < 0) {
            code = 8;
            diff = -diff;
        }
        if (diff >= step) { code |= 4; diff -= step; }
        if (diff >= step >> 1) { code |= 2; diff -= step >> 1; }
        if (diff >= step >> 2) { code |= 1; }
        step_state(s, code);

        uint8_t *b = &out[pos >> 1];
        if (pos & 1) {
            *b = (uint8_t)((*b & 0x0F) | (code << 4));
        } else {
            *b = code;   /* low nibble first; clears the high nibble */
        }
    }
}

void ima_adpcm_decode(ima_adpcm_state_t *s, const uint8_t *in, size_t pos, int16_t *pcm, size_t n)
{
    for (size_t i = 0; i < n; i++, pos++) {
        const uint8_t byte = in[pos >> 1];
        const uint8_t code = (pos & 1) ? (byte >> 4) : (byte & 0x0F);
        pcm[i] = step_state(s, code);
    }
}
