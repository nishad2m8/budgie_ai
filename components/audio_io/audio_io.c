// SPDX-License-Identifier: Apache-2.0
//
// codec_lock serializes every codec open/read/write/close. The capture task
// owns the microphone; playback runs in the caller's task. A playback "session"
// spans the audio_io_play() calls of one clip until audio_io_play_end().
//
// Recordings are stored as 16-bit PCM, or as IMA ADPCM (4:1) when
// config.compress is set (boards without PSRAM). Readers always get PCM.

#include "audio_io.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "esp_check.h"
#include "app_mem.h"
#include "esp_heap_caps.h"
#include "esp_memory_utils.h"
#include "ima_adpcm.h"
#include "board_audio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

static const char *TAG = "audio_io";

#define CAPTURE_TASK_STACK    4096
#define CAPTURE_TASK_PRIO     6
#define CAPTURE_CHUNK_MS      20
#define PLAY_CHUNK_SAMPLES    1024
#define STOP_WAIT_MS          2000
#define RECORD_MIN_MS         1500    /* shorter buffers are not worth recording */
#define RECORD_HEAP_RESERVE   (56 * 1024)   /* left free for the HTTPS upload */
#define CAPTURE_FRAME_MAX     (48000 * CAPTURE_CHUNK_MS / 1000)
#define BITS_PER_SAMPLE       16
#define CHIRP_RATE            16000
#define CHIRP_TONE1_HZ        1800.0f
#define CHIRP_TONE2_HZ        2600.0f
#define CHIRP_TONE1_MS        60
#define CHIRP_TONE2_MS        80
#define CHIRP_AMPLITUDE       9000.0f
#define CHIRP_FADE_SAMPLES    80
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

struct audio_io_t {
    audio_io_config_t config;
    SemaphoreHandle_t codec_lock;
    SemaphoreHandle_t record_done;
    TaskHandle_t capture_task;

    uint8_t *record_buf;             /* PCM16 or IMA ADPCM, see compress */
    size_t record_max;               /* samples for max_record_ms */
    size_t record_capacity;          /* samples that fit the current buffer */
    volatile size_t recorded;        /* samples, written by the capture task */
    int16_t *frame;                  /* capture scratch (compress mode) */
    ima_adpcm_state_t enc;
    ima_adpcm_state_t dec;           /* reader state */
    size_t read_pos;                 /* reader position, samples */
    volatile bool recording;         /* a recording was started and not yet collected */
    volatile bool stop_request;
    volatile bool exit_request;
    bool chirp_first;

    volatile bool playing;           /* inside a playback session */
    volatile bool abort_play;
    uint32_t spk_rate;               /* 0 when the speaker is closed */
    uint8_t volume;

    int16_t *chirp;
    size_t chirp_samples;

    audio_io_record_full_cb_t full_cb;
    void *full_cb_ctx;
};

/* ---------- Speaker (codec_lock held) ---------- */

static void speaker_close_locked(audio_io_handle_t h)
{
    if (h->spk_rate != 0) {
        board_audio_spk_close();
        h->spk_rate = 0;
    }
}

static esp_err_t speaker_open_locked(audio_io_handle_t h, uint32_t rate)
{
    if (h->spk_rate == rate) {
        return ESP_OK;
    }
    speaker_close_locked(h);
    ESP_RETURN_ON_ERROR(board_audio_spk_open(rate, h->volume), TAG, "speaker open at %u Hz failed",
                        (unsigned)rate);
    h->spk_rate = rate;
    return ESP_OK;
}

/* ---------- Capture task ---------- */

static void capture_one(audio_io_handle_t h)
{
    xSemaphoreTake(h->codec_lock, portMAX_DELAY);
    speaker_close_locked(h);   /* shared I2S: never both directions at once */

    if (board_audio_mic_open(h->config.record_rate, h->config.mic_gain_db) != ESP_OK) {
        ESP_LOGE(TAG, "microphone open failed");
        xSemaphoreGive(h->codec_lock);
        return;
    }

    const size_t chunk = h->config.record_rate * CAPTURE_CHUNK_MS / 1000;
    ima_adpcm_reset(&h->enc);
    while (!h->stop_request && h->recorded + chunk <= h->record_capacity) {
        int16_t *dst = h->config.compress ? h->frame : (int16_t *)h->record_buf + h->recorded;
        if (board_audio_mic_read(dst, chunk) != ESP_OK) {
            ESP_LOGW(TAG, "microphone read failed");
            break;
        }
        if (h->config.compress) {
            ima_adpcm_encode(&h->enc, h->frame, chunk, h->record_buf, h->recorded);
        }
        h->recorded += chunk;
    }
    board_audio_mic_close();
    xSemaphoreGive(h->codec_lock);
}

static void capture_task(void *arg)
{
    audio_io_handle_t h = arg;
    while (true) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        if (h->exit_request) {
            break;
        }
        if (h->chirp_first) {
            audio_io_chirp(h);
        }
        capture_one(h);
        const bool hit_limit = !h->stop_request;
        xSemaphoreGive(h->record_done);
        if (hit_limit && h->full_cb != NULL) {
            h->full_cb(h->full_cb_ctx);
        }
    }
    h->capture_task = NULL;
    vTaskDelete(NULL);
}

/* ---------- Chirp ---------- */

static void make_tone(int16_t *out, size_t n, float hz)
{
    for (size_t i = 0; i < n; i++) {
        float env = 1.0f;
        if (i < CHIRP_FADE_SAMPLES) {
            env = (float)i / CHIRP_FADE_SAMPLES;
        } else if (n - i < CHIRP_FADE_SAMPLES) {
            env = (float)(n - i) / CHIRP_FADE_SAMPLES;
        }
        out[i] = (int16_t)(CHIRP_AMPLITUDE * env * sinf(2.0f * (float)M_PI * hz * (float)i / CHIRP_RATE));
    }
}

static esp_err_t build_chirp(audio_io_handle_t h)
{
    const size_t n1 = CHIRP_RATE * CHIRP_TONE1_MS / 1000;
    const size_t n2 = CHIRP_RATE * CHIRP_TONE2_MS / 1000;
    h->chirp = app_malloc_large((n1 + n2) * sizeof(int16_t));
    ESP_RETURN_ON_FALSE(h->chirp != NULL, ESP_ERR_NO_MEM, TAG, "no memory for chirp");
    make_tone(h->chirp, n1, CHIRP_TONE1_HZ);
    make_tone(h->chirp + n1, n2, CHIRP_TONE2_HZ);
    h->chirp_samples = n1 + n2;
    return ESP_OK;
}

/* ---------- Public API ---------- */

esp_err_t audio_io_create(const audio_io_config_t *config, audio_io_handle_t *ret_handle)
{
    ESP_RETURN_ON_FALSE(config != NULL && ret_handle != NULL && config->record_rate > 0 &&
                        config->max_record_ms > 0, ESP_ERR_INVALID_ARG, TAG, "bad args");

    audio_io_handle_t h = calloc(1, sizeof(*h));
    ESP_RETURN_ON_FALSE(h != NULL, ESP_ERR_NO_MEM, TAG, "no memory");
    h->config = *config;
    h->volume = config->volume > 100 ? 100 : config->volume;

    esp_err_t err = ESP_ERR_NO_MEM;
    h->codec_lock = xSemaphoreCreateMutex();
    h->record_done = xSemaphoreCreateBinary();
    h->record_max = (size_t)config->record_rate * config->max_record_ms / 1000;
    /* The recording buffer is allocated per recording (audio_io_record_start)
     * and freed by audio_io_release_recording(), so boards without PSRAM get
     * that RAM back for TLS and the UI between recordings. */
    if (h->codec_lock == NULL || h->record_done == NULL) {
        goto fail;
    }
    if (config->compress) {
        if (config->record_rate * CAPTURE_CHUNK_MS / 1000 > CAPTURE_FRAME_MAX) {
            err = ESP_ERR_INVALID_ARG;
            goto fail;
        }
        h->frame = malloc(CAPTURE_FRAME_MAX * sizeof(int16_t));
        if (h->frame == NULL) {
            goto fail;
        }
    }
    if ((err = build_chirp(h)) != ESP_OK) {
        goto fail;
    }

    if ((err = board_audio_init()) != ESP_OK) {
        ESP_LOGE(TAG, "codec init failed");
        goto fail;
    }

    if (xTaskCreate(capture_task, "audio_capture", CAPTURE_TASK_STACK, h, CAPTURE_TASK_PRIO,
                    &h->capture_task) != pdPASS) {
        err = ESP_ERR_NO_MEM;
        goto fail;
    }
    *ret_handle = h;
    return ESP_OK;

fail:
    audio_io_delete(h);
    return err;
}

void audio_io_delete(audio_io_handle_t h)
{
    if (h == NULL) {
        return;
    }
    if (h->capture_task != NULL) {
        h->stop_request = true;
        h->exit_request = true;
        xTaskNotifyGive(h->capture_task);
        for (int i = 0; i < 50 && h->capture_task != NULL; i++) {
            vTaskDelay(pdMS_TO_TICKS(CAPTURE_CHUNK_MS));
        }
    }
    if (h->codec_lock != NULL) {
        xSemaphoreTake(h->codec_lock, portMAX_DELAY);
        speaker_close_locked(h);
        xSemaphoreGive(h->codec_lock);
        vSemaphoreDelete(h->codec_lock);
    }
    if (h->record_done != NULL) {
        vSemaphoreDelete(h->record_done);
    }
    /* Codec devices belong to the board and stay alive */
    free(h->record_buf);
    free(h->frame);
    free(h->chirp);
    free(h);
}

static size_t record_bytes(const audio_io_handle_t h, size_t samples)
{
    return h->config.compress ? (samples + 1) / 2 : samples * sizeof(int16_t);
}

/* Largest buffer up to max_record_ms that still leaves RECORD_HEAP_RESERVE
 * free (internal RAM only matters on boards without PSRAM) */
static esp_err_t alloc_record_buf(audio_io_handle_t h)
{
    const size_t min_samples = (size_t)h->config.record_rate * RECORD_MIN_MS / 1000;
    for (size_t samples = h->record_max; samples >= min_samples; samples -= samples / 4) {
        uint8_t *buf = app_malloc_large(record_bytes(h, samples));
        if (buf == NULL) {
            continue;
        }
        const bool in_psram = esp_ptr_external_ram(buf);
        if (in_psram || heap_caps_get_free_size(MALLOC_CAP_INTERNAL) >= RECORD_HEAP_RESERVE) {
            h->record_buf = buf;
            h->record_capacity = samples;
            if (samples < h->record_max) {
                ESP_LOGW(TAG, "low memory: recording limited to %u ms",
                         (unsigned)(samples * 1000 / h->config.record_rate));
            }
            return ESP_OK;
        }
        free(buf);
    }
    ESP_LOGE(TAG, "no memory for a recording (free %u, largest %u)",
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
             (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
    return ESP_ERR_NO_MEM;
}

void audio_io_register_cb(audio_io_handle_t h, audio_io_record_full_cb_t cb, void *user_ctx)
{
    if (h != NULL) {
        h->full_cb = cb;
        h->full_cb_ctx = user_ctx;
    }
}

esp_err_t audio_io_record_start(audio_io_handle_t h, bool chirp_first)
{
    ESP_RETURN_ON_FALSE(h != NULL, ESP_ERR_INVALID_ARG, TAG, "null handle");
    ESP_RETURN_ON_FALSE(!h->recording, ESP_ERR_INVALID_STATE, TAG, "already recording");
    if (h->record_buf == NULL) {
        ESP_RETURN_ON_ERROR(alloc_record_buf(h), TAG, "record buffer");
    }
    if (h->playing) {
        h->abort_play = true;
    }
    xSemaphoreTake(h->record_done, 0);   /* drop a stale completion */
    h->recorded = 0;
    h->stop_request = false;
    h->chirp_first = chirp_first;
    h->recording = true;
    xTaskNotifyGive(h->capture_task);
    return ESP_OK;
}

esp_err_t audio_io_record_stop(audio_io_handle_t h, size_t *samples)
{
    ESP_RETURN_ON_FALSE(h != NULL && samples != NULL, ESP_ERR_INVALID_ARG, TAG, "bad args");
    *samples = 0;
    ESP_RETURN_ON_FALSE(h->recording, ESP_ERR_INVALID_STATE, TAG, "not recording");
    h->stop_request = true;
    const bool done = xSemaphoreTake(h->record_done, pdMS_TO_TICKS(STOP_WAIT_MS)) == pdTRUE;
    h->recording = false;
    ESP_RETURN_ON_FALSE(done, ESP_ERR_TIMEOUT, TAG, "capture did not stop");
    *samples = h->recorded;
    return ESP_OK;
}

void audio_io_recording_rewind(audio_io_handle_t h)
{
    if (h != NULL) {
        h->read_pos = 0;
        ima_adpcm_reset(&h->dec);
    }
}

size_t audio_io_recording_read(audio_io_handle_t h, int16_t *pcm, size_t max_samples)
{
    if (h == NULL || pcm == NULL || h->record_buf == NULL || h->recording) {
        return 0;
    }
    size_t n = h->recorded - h->read_pos;
    if (n > max_samples) {
        n = max_samples;
    }
    if (h->config.compress) {
        ima_adpcm_decode(&h->dec, h->record_buf, h->read_pos, pcm, n);
    } else {
        memcpy(pcm, (const int16_t *)h->record_buf + h->read_pos, n * sizeof(int16_t));
    }
    h->read_pos += n;
    return n;
}

void audio_io_release_recording(audio_io_handle_t h)
{
    if (h != NULL && !h->recording) {
        free(h->record_buf);
        h->record_buf = NULL;
        h->recorded = 0;
    }
}

bool audio_io_is_recording(audio_io_handle_t h)
{
    return h != NULL && h->recording;
}

uint32_t audio_io_record_rate(audio_io_handle_t h)
{
    return h != NULL ? h->config.record_rate : 0;
}

esp_err_t audio_io_play(audio_io_handle_t h, const int16_t *pcm, size_t samples, uint32_t sample_rate)
{
    ESP_RETURN_ON_FALSE(h != NULL && pcm != NULL && sample_rate > 0, ESP_ERR_INVALID_ARG,
                        TAG, "bad args");
    h->playing = true;
    if (h->abort_play) {
        return ESP_ERR_INVALID_STATE;
    }

    xSemaphoreTake(h->codec_lock, portMAX_DELAY);
    esp_err_t err = speaker_open_locked(h, sample_rate);
    for (size_t off = 0; err == ESP_OK && off < samples; off += PLAY_CHUNK_SAMPLES) {
        if (h->abort_play) {
            err = ESP_ERR_INVALID_STATE;
            break;
        }
        const size_t n = (samples - off) < PLAY_CHUNK_SAMPLES ? (samples - off) : PLAY_CHUNK_SAMPLES;
        if (board_audio_spk_write(pcm + off, n) != ESP_OK) {
            err = ESP_FAIL;
        }
    }
    xSemaphoreGive(h->codec_lock);
    return err;
}

void audio_io_play_end(audio_io_handle_t h)
{
    if (h == NULL) {
        return;
    }
    xSemaphoreTake(h->codec_lock, portMAX_DELAY);
    speaker_close_locked(h);
    h->playing = false;
    h->abort_play = false;
    xSemaphoreGive(h->codec_lock);
}

void audio_io_abort_playback(audio_io_handle_t h)
{
    if (h != NULL && h->playing) {
        h->abort_play = true;
    }
}

esp_err_t audio_io_chirp(audio_io_handle_t h)
{
    ESP_RETURN_ON_FALSE(h != NULL, ESP_ERR_INVALID_ARG, TAG, "null handle");
    /* Independent of the playback session flags, so it never clears an abort
     * aimed at a reply that is being interrupted */
    xSemaphoreTake(h->codec_lock, portMAX_DELAY);
    esp_err_t err = speaker_open_locked(h, CHIRP_RATE);
    if (err == ESP_OK && board_audio_spk_write(h->chirp, h->chirp_samples) != ESP_OK) {
        err = ESP_FAIL;
    }
    speaker_close_locked(h);
    xSemaphoreGive(h->codec_lock);
    return err;
}

esp_err_t audio_io_set_volume(audio_io_handle_t h, uint8_t volume)
{
    ESP_RETURN_ON_FALSE(h != NULL, ESP_ERR_INVALID_ARG, TAG, "null handle");
    xSemaphoreTake(h->codec_lock, portMAX_DELAY);
    h->volume = volume > 100 ? 100 : volume;
    if (h->spk_rate != 0) {
        board_audio_spk_set_volume(h->volume);
    }
    xSemaphoreGive(h->codec_lock);
    return ESP_OK;
}
