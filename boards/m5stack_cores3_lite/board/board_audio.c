// SPDX-License-Identifier: Apache-2.0
//
// AW88298 (1 W speaker amplifier, I2S standard) + ES7210 (mic ADC, I2S TDM) on
// one duplex I2S port, as in the XiaoZhi CoreS3 board. The microphone is read
// as slot 0 of a 4-slot TDM frame, which esp_codec_dev returns as mono.
// The amplifier's reset line is released at boot (board_expander.c).

#include "board_audio.h"
#include "board_internal.h"
#include "board_pins.h"

#include "driver/i2s_std.h"
#include "driver/i2s_tdm.h"
#include "esp_check.h"
#include "esp_codec_dev.h"
#include "esp_codec_dev_defaults.h"
#include "esp_log.h"

static const char *TAG = "board_audio";

#define DEFAULT_RATE       16000
#define DMA_DESC_NUM       6
#define DMA_FRAME_NUM      240
#define MIC_TDM_SLOTS      4

static struct {
    i2s_chan_handle_t tx;
    i2s_chan_handle_t rx;
    esp_codec_dev_handle_t spk;
    esp_codec_dev_handle_t mic;
} s_audio;

static esp_err_t i2s_init(void)
{
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    chan_cfg.dma_desc_num = DMA_DESC_NUM;
    chan_cfg.dma_frame_num = DMA_FRAME_NUM;
    chan_cfg.auto_clear_after_cb = true;
    ESP_RETURN_ON_ERROR(i2s_new_channel(&chan_cfg, &s_audio.tx, &s_audio.rx), TAG, "i2s channels");

    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(DEFAULT_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = BOARD_I2S_MCLK,
            .bclk = BOARD_I2S_BCLK,
            .ws = BOARD_I2S_WS,
            .dout = BOARD_I2S_DOUT,
            .din = I2S_GPIO_UNUSED,
        },
    };
    std_cfg.clk_cfg.mclk_multiple = I2S_MCLK_MULTIPLE_256;

    i2s_tdm_config_t tdm_cfg = {
        .clk_cfg = I2S_TDM_CLK_DEFAULT_CONFIG(DEFAULT_RATE),
        .slot_cfg = I2S_TDM_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO,
                        I2S_TDM_SLOT0 | I2S_TDM_SLOT1 | I2S_TDM_SLOT2 | I2S_TDM_SLOT3),
        .gpio_cfg = {
            .mclk = BOARD_I2S_MCLK,
            .bclk = BOARD_I2S_BCLK,
            .ws = BOARD_I2S_WS,
            .dout = I2S_GPIO_UNUSED,
            .din = BOARD_I2S_DIN,
        },
    };
    tdm_cfg.clk_cfg.mclk_multiple = I2S_MCLK_MULTIPLE_256;
    tdm_cfg.clk_cfg.bclk_div = 8;

    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(s_audio.tx, &std_cfg), TAG, "tx std");
    ESP_RETURN_ON_ERROR(i2s_channel_init_tdm_mode(s_audio.rx, &tdm_cfg), TAG, "rx tdm");
    return ESP_OK;
}

esp_err_t board_audio_init(void)
{
    if (s_audio.spk != NULL) {
        return ESP_OK;
    }
    ESP_RETURN_ON_ERROR(i2s_init(), TAG, "i2s");

    audio_codec_i2s_cfg_t i2s_cfg = {
        .port = I2S_NUM_0,
        .rx_handle = s_audio.rx,
        .tx_handle = s_audio.tx,
    };
    const audio_codec_data_if_t *data_if = audio_codec_new_i2s_data(&i2s_cfg);
    const audio_codec_gpio_if_t *gpio_if = audio_codec_new_gpio();
    ESP_RETURN_ON_FALSE(data_if != NULL && gpio_if != NULL, ESP_ERR_NO_MEM, TAG, "codec if");

    /* Speaker: AW88298 */
    audio_codec_i2c_cfg_t i2c_cfg = {
        .port = BOARD_I2C_PORT,
        .addr = BOARD_AW88298_ADDR << 1,    /* esp_codec_dev takes 8-bit addresses */
        .bus_handle = board_i2c_bus(),
    };
    const audio_codec_ctrl_if_t *out_ctrl = audio_codec_new_i2c_ctrl(&i2c_cfg);
    ESP_RETURN_ON_FALSE(out_ctrl != NULL, ESP_FAIL, TAG, "aw88298 ctrl");
    aw88298_codec_cfg_t aw88298_cfg = {
        .ctrl_if = out_ctrl,
        .gpio_if = gpio_if,
        .reset_pin = GPIO_NUM_NC,
        .hw_gain = { .pa_voltage = 5.0, .codec_dac_voltage = 3.3, .pa_gain = 1 },
    };
    const audio_codec_if_t *out_codec = aw88298_codec_new(&aw88298_cfg);
    ESP_RETURN_ON_FALSE(out_codec != NULL, ESP_FAIL, TAG, "aw88298");
    esp_codec_dev_cfg_t spk_cfg = {
        .dev_type = ESP_CODEC_DEV_TYPE_OUT,
        .codec_if = out_codec,
        .data_if = data_if,
    };
    s_audio.spk = esp_codec_dev_new(&spk_cfg);

    /* Microphone: ES7210 */
    i2c_cfg.addr = BOARD_ES7210_ADDR << 1;
    const audio_codec_ctrl_if_t *in_ctrl = audio_codec_new_i2c_ctrl(&i2c_cfg);
    ESP_RETURN_ON_FALSE(in_ctrl != NULL, ESP_FAIL, TAG, "es7210 ctrl");
    es7210_codec_cfg_t es7210_cfg = {
        .ctrl_if = in_ctrl,
        .mic_selected = ES7210_SEL_MIC1 | ES7210_SEL_MIC2 | ES7210_SEL_MIC3 | ES7210_SEL_MIC4,
    };
    const audio_codec_if_t *in_codec = es7210_codec_new(&es7210_cfg);
    ESP_RETURN_ON_FALSE(in_codec != NULL, ESP_FAIL, TAG, "es7210");
    esp_codec_dev_cfg_t mic_cfg = {
        .dev_type = ESP_CODEC_DEV_TYPE_IN,
        .codec_if = in_codec,
        .data_if = data_if,
    };
    s_audio.mic = esp_codec_dev_new(&mic_cfg);

    ESP_RETURN_ON_FALSE(s_audio.spk != NULL && s_audio.mic != NULL, ESP_FAIL, TAG, "codec dev");
    ESP_LOGI(TAG, "AW88298 + ES7210 ready");
    return ESP_OK;
}

esp_err_t board_audio_mic_open(uint32_t sample_rate, float gain_db)
{
    esp_codec_dev_sample_info_t fs = {
        .bits_per_sample = 16,
        .channel = MIC_TDM_SLOTS,
        .channel_mask = ESP_CODEC_DEV_MAKE_CHANNEL_MASK(0),
        .sample_rate = sample_rate,
    };
    ESP_RETURN_ON_FALSE(esp_codec_dev_open(s_audio.mic, &fs) == ESP_CODEC_DEV_OK, ESP_FAIL, TAG, "mic open");
    esp_codec_dev_set_in_channel_gain(s_audio.mic, ESP_CODEC_DEV_MAKE_CHANNEL_MASK(0), gain_db);
    return ESP_OK;
}

esp_err_t board_audio_mic_read(int16_t *pcm, size_t samples)
{
    return esp_codec_dev_read(s_audio.mic, pcm, (int)(samples * sizeof(int16_t))) == ESP_CODEC_DEV_OK
           ? ESP_OK : ESP_FAIL;
}

void board_audio_mic_close(void)
{
    esp_codec_dev_close(s_audio.mic);
}

esp_err_t board_audio_spk_open(uint32_t sample_rate, uint8_t volume)
{
    esp_codec_dev_sample_info_t fs = {
        .bits_per_sample = 16,
        .channel = 1,
        .sample_rate = sample_rate,
    };
    ESP_RETURN_ON_FALSE(esp_codec_dev_open(s_audio.spk, &fs) == ESP_CODEC_DEV_OK, ESP_FAIL, TAG,
                        "speaker open at %u Hz", (unsigned)sample_rate);
    esp_codec_dev_set_out_vol(s_audio.spk, volume);
    return ESP_OK;
}

esp_err_t board_audio_spk_write(const int16_t *pcm, size_t samples)
{
    return esp_codec_dev_write(s_audio.spk, (void *)pcm, (int)(samples * sizeof(int16_t))) == ESP_CODEC_DEV_OK
           ? ESP_OK : ESP_FAIL;
}

esp_err_t board_audio_spk_set_volume(uint8_t volume)
{
    return esp_codec_dev_set_out_vol(s_audio.spk, volume) == ESP_CODEC_DEV_OK ? ESP_OK : ESP_FAIL;
}

void board_audio_spk_close(void)
{
    esp_codec_dev_close(s_audio.spk);
}
