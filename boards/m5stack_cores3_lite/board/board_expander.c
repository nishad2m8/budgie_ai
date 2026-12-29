// SPDX-License-Identifier: Apache-2.0
//
// AW9523B IO expander, accessed directly by register (values from M5GFX). It
// holds the reset lines of the LCD, touch, amplifier and camera, and enables
// the 5 V boost converter. The 5 V output to the M5-Bus stays off: nothing in
// this firmware needs it, and switching it on can brown out a weak USB supply.

#include "board_internal.h"
#include "board_pins.h"

#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "aw9523";

#define REG_OUTPUT_P0      0x02
#define REG_OUTPUT_P1      0x03
#define REG_CONFIG_P0      0x04    /* 1 = input */
#define REG_CONFIG_P1      0x05
#define REG_ID             0x10
#define REG_GCR            0x11    /* bit4 port 0 push-pull (else open drain) */
#define REG_LEDMODE_P0     0x12    /* 1 = GPIO, 0 = LED driver */
#define REG_LEDMODE_P1     0x13

#define CHIP_ID            0x23
#define RESET_LOW_MS       20
#define RESET_BOOT_MS      50

/* Everything out of reset */
#define OUT_P0             (BOARD_EXP0_TOUCH_RST | BOARD_EXP0_AMP_RST)
#define OUT_P1             (BOARD_EXP1_CAM_RST | BOARD_EXP1_LCD_RST | BOARD_EXP1_BOOST_EN)

static i2c_master_dev_handle_t s_dev;

static esp_err_t reg_write(uint8_t reg, uint8_t val)
{
    const uint8_t buf[2] = { reg, val };
    return i2c_master_transmit(s_dev, buf, sizeof(buf), 100);
}

esp_err_t board_expander_init(void)
{
    const i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = BOARD_AW9523_ADDR,
        .scl_speed_hz = 400000,
    };
    ESP_RETURN_ON_ERROR(i2c_master_bus_add_device(board_i2c_bus(), &dev_cfg, &s_dev), TAG, "add");

    const uint8_t id_reg = REG_ID;
    uint8_t id = 0;
    ESP_RETURN_ON_ERROR(i2c_master_transmit_receive(s_dev, &id_reg, 1, &id, 1, 100), TAG, "not responding");
    if (id != CHIP_ID) {
        ESP_LOGW(TAG, "unexpected chip id 0x%02x", id);
    }

    /* Levels before directions, so no output glitches high while resetting */
    ESP_RETURN_ON_ERROR(reg_write(REG_OUTPUT_P0, 0), TAG, "p0 low");
    ESP_RETURN_ON_ERROR(reg_write(REG_OUTPUT_P1, BOARD_EXP1_BOOST_EN), TAG, "p1 low");
    ESP_RETURN_ON_ERROR(reg_write(REG_GCR, 0x10), TAG, "push-pull");
    ESP_RETURN_ON_ERROR(reg_write(REG_LEDMODE_P0, 0xFF), TAG, "p0 mode");
    ESP_RETURN_ON_ERROR(reg_write(REG_LEDMODE_P1, 0xFF), TAG, "p1 mode");
    ESP_RETURN_ON_ERROR(reg_write(REG_CONFIG_P0, BOARD_EXP0_INPUTS), TAG, "p0 dir");
    ESP_RETURN_ON_ERROR(reg_write(REG_CONFIG_P1, BOARD_EXP1_INPUTS), TAG, "p1 dir");
    vTaskDelay(pdMS_TO_TICKS(RESET_LOW_MS));
    ESP_RETURN_ON_ERROR(reg_write(REG_OUTPUT_P0, OUT_P0), TAG, "p0 out");
    ESP_RETURN_ON_ERROR(reg_write(REG_OUTPUT_P1, OUT_P1), TAG, "p1 out");
    vTaskDelay(pdMS_TO_TICKS(RESET_BOOT_MS));
    return ESP_OK;
}

esp_err_t board_expander_reset_lcd(void)
{
    ESP_RETURN_ON_FALSE(s_dev != NULL, ESP_ERR_INVALID_STATE, TAG, "no expander");
    ESP_RETURN_ON_ERROR(reg_write(REG_OUTPUT_P1, OUT_P1 & ~BOARD_EXP1_LCD_RST), TAG, "lcd reset");
    vTaskDelay(pdMS_TO_TICKS(RESET_LOW_MS));
    ESP_RETURN_ON_ERROR(reg_write(REG_OUTPUT_P1, OUT_P1), TAG, "lcd release");
    vTaskDelay(pdMS_TO_TICKS(120));    /* ILI9342: 120 ms from reset to sleep-out */
    return ESP_OK;
}
