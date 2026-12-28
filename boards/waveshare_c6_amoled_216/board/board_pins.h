// SPDX-License-Identifier: Apache-2.0
//
// Waveshare ESP32-C6-Touch-AMOLED-2.16: every GPIO the firmware uses.
// Sources: Waveshare ESP-IDF v5.5.3 examples (DisplayPort defaults) and the
// XiaoZhi v2.2.5 board file; both agree on these values.
#pragma once

#include "driver/gpio.h"

/* Shared I2C: AXP2101 (0x34), CST9217 touch, ES8311 (0x18), ES7210 (0x40), QMI8658, PCF85063 */
#define BOARD_I2C_PORT        I2C_NUM_0
#define BOARD_I2C_SCL         GPIO_NUM_7
#define BOARD_I2C_SDA         GPIO_NUM_8
#define BOARD_AXP2101_ADDR    0x34

/* QSPI AMOLED 480x480 (SH8601 command set). Reset is ALDO3 of the AXP2101. */
#define BOARD_LCD_SPI_HOST    SPI2_HOST
#define BOARD_LCD_H_RES       480
#define BOARD_LCD_V_RES       480
#define BOARD_LCD_CS          GPIO_NUM_15
#define BOARD_LCD_PCLK        GPIO_NUM_0
#define BOARD_LCD_D0          GPIO_NUM_1
#define BOARD_LCD_D1          GPIO_NUM_2
#define BOARD_LCD_D2          GPIO_NUM_3
#define BOARD_LCD_D3          GPIO_NUM_4
#define BOARD_LCD_RST         GPIO_NUM_NC

/* CST9217 touch */
#define BOARD_TP_RST          GPIO_NUM_11
#define BOARD_TP_INT          GPIO_NUM_5

/* Audio: ES8311 (speaker DAC) + ES7210 (mic ADC, TDM), shared I2S clocks */
#define BOARD_I2S_MCLK        GPIO_NUM_19
#define BOARD_I2S_BCLK        GPIO_NUM_20
#define BOARD_I2S_DIN         GPIO_NUM_21
#define BOARD_I2S_WS          GPIO_NUM_22
#define BOARD_I2S_DOUT        GPIO_NUM_23
#define BOARD_PA_PIN          GPIO_NUM_NC
#define BOARD_ES8311_ADDR     0x18   /* 7-bit */
#define BOARD_ES7210_ADDR     0x40   /* 7-bit */

/* Keys: BOOT is a GPIO; PWR is read through the AXP2101 */
#define BOARD_BOOT_KEY        GPIO_NUM_9
