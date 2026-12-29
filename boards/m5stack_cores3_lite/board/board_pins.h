// SPDX-License-Identifier: Apache-2.0
//
// M5Stack CoreS3 Lite: every GPIO and IO-expander pin the firmware uses.
// Sources: M5Stack CoreS3-Lite docs, Espressif's m5stack_core_s3 BSP and
// M5GFX/M5Unified. (The docs table lists G13/G14 of the I2S bus the other way
// round; the BSP, M5Unified and XiaoZhi all agree on the values below.)
#pragma once

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "hal/i2c_types.h"

/* Shared I2C: AXP2101 (0x34), AW9523B (0x58), FT6336U (0x38), AW88298 (0x36),
 * ES7210 (0x40), GC0308 (0x21), BMI270, BM8563, LTR-553 */
#define BOARD_I2C_PORT        I2C_NUM_1
#define BOARD_I2C_SCL         GPIO_NUM_11
#define BOARD_I2C_SDA         GPIO_NUM_12
#define BOARD_AXP2101_ADDR    0x34
#define BOARD_AW9523_ADDR     0x58

/* SPI LCD 320x240 (ILI9342C, or ILI9342E on units made since August 2026).
 * Reset is on the IO expander, the backlight is DLDO1 of the AXP2101. */
#define BOARD_LCD_SPI_HOST    SPI3_HOST
#define BOARD_LCD_H_RES       320
#define BOARD_LCD_V_RES       240
#define BOARD_LCD_CS          GPIO_NUM_3
#define BOARD_LCD_PCLK        GPIO_NUM_36
#define BOARD_LCD_MOSI        GPIO_NUM_37
#define BOARD_LCD_DC          GPIO_NUM_35   /* also the microSD MISO */

/* microSD (not used): kept deselected, a selected card would drive BOARD_LCD_DC */
#define BOARD_SD_CS           GPIO_NUM_4

/* FT6336U touch: reset and interrupt are on the IO expander, so it is polled */
#define BOARD_FT6336_ADDR     0x38

/* Audio: AW88298 (speaker amplifier) + ES7210 (mic ADC, TDM), shared I2S clocks */
#define BOARD_I2S_MCLK        GPIO_NUM_0
#define BOARD_I2S_BCLK        GPIO_NUM_34
#define BOARD_I2S_DIN         GPIO_NUM_14
#define BOARD_I2S_WS          GPIO_NUM_33
#define BOARD_I2S_DOUT        GPIO_NUM_13
#define BOARD_AW88298_ADDR    0x36   /* 7-bit */
#define BOARD_ES7210_ADDR     0x40   /* 7-bit */

/* GC0308 camera: 8-bit parallel, own 20 MHz oscillator (no XCLK pin), SCCB on the shared I2C */
#define BOARD_CAM_D0          GPIO_NUM_39
#define BOARD_CAM_D1          GPIO_NUM_40
#define BOARD_CAM_D2          GPIO_NUM_41
#define BOARD_CAM_D3          GPIO_NUM_42
#define BOARD_CAM_D4          GPIO_NUM_15
#define BOARD_CAM_D5          GPIO_NUM_16
#define BOARD_CAM_D6          GPIO_NUM_48
#define BOARD_CAM_D7          GPIO_NUM_47
#define BOARD_CAM_VSYNC       GPIO_NUM_46
#define BOARD_CAM_HREF        GPIO_NUM_38
#define BOARD_CAM_PCLK        GPIO_NUM_45
#define BOARD_CAM_H_RES       320
#define BOARD_CAM_V_RES       240

/* AW9523B IO expander, port 0 */
#define BOARD_EXP0_TOUCH_RST  (1u << 0)
#define BOARD_EXP0_BUS_OUT_EN (1u << 1)     /* 5 V out to the M5-Bus / Port A: left off */
#define BOARD_EXP0_AMP_RST    (1u << 2)
#define BOARD_EXP0_INPUTS     0x18          /* P0_3, P0_4 */
/* AW9523B IO expander, port 1 */
#define BOARD_EXP1_CAM_RST    (1u << 0)
#define BOARD_EXP1_LCD_RST    (1u << 1)
#define BOARD_EXP1_BOOST_EN   (1u << 7)     /* 5 V boost converter */
#define BOARD_EXP1_INPUTS     0x0C          /* P1_2 touch INT, P1_3 amplifier INT */
