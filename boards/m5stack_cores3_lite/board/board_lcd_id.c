// SPDX-License-Identifier: Apache-2.0
//
// Asks the LCD controller which chip it is, before the SPI driver takes the
// pins. Same method as M5GFX (MIT, Copyright (c) M5Stack): only the ILI9342E
// accepts the DDh key, only the ILI9342C the C8h key. The panel answers on
// MOSI (3-wire bus), so this is a slow software SPI. The caller must reset the
// LCD afterwards.

#include "board_internal.h"
#include "board_pins.h"

#include "esp_log.h"
#include "esp_rom_sys.h"

static const char *TAG = "board_lcd_id";

#define HALF_CLOCK_US   1
#define ID_TRIES        5
#define REG_READ_INDEX  0xD9    /* 0x10 | n: the next read returns parameter n */

static void clock_pulse(void)
{
    esp_rom_delay_us(HALF_CLOCK_US);
    gpio_set_level(BOARD_LCD_PCLK, 1);
    esp_rom_delay_us(HALF_CLOCK_US);
    gpio_set_level(BOARD_LCD_PCLK, 0);
    esp_rom_delay_us(HALF_CLOCK_US);
}

static void send_byte(bool is_data, uint8_t value)
{
    gpio_set_level(BOARD_LCD_DC, is_data);
    for (int bit = 7; bit >= 0; bit--) {
        gpio_set_level(BOARD_LCD_MOSI, (value >> bit) & 1);
        clock_pulse();
    }
}

static void write_reg(uint8_t cmd, const uint8_t *data, size_t len)
{
    gpio_set_level(BOARD_LCD_CS, 0);
    send_byte(false, cmd);
    for (size_t i = 0; i < len; i++) {
        send_byte(true, data[i]);
    }
    send_byte(false, 0x00);    /* NOP */
    gpio_set_level(BOARD_LCD_CS, 1);
}

static void write_reg8(uint8_t cmd, uint8_t value)
{
    write_reg(cmd, &value, 1);
}

/* Returns bits 6..0 of the parameter: the first bit is lost to bus turnaround */
static uint8_t read_param(uint8_t cmd, uint8_t index)
{
    write_reg8(REG_READ_INDEX, 0x10 | index);
    gpio_set_level(BOARD_LCD_CS, 0);
    send_byte(false, cmd);
    gpio_set_level(BOARD_LCD_DC, 1);
    gpio_set_direction(BOARD_LCD_MOSI, GPIO_MODE_INPUT);
    clock_pulse();
    uint8_t value = 0;
    for (int bit = 7; bit >= 0; bit--) {
        esp_rom_delay_us(HALF_CLOCK_US);    /* sample at the end of the low phase */
        value |= (uint8_t)(gpio_get_level(BOARD_LCD_MOSI) << bit);
        gpio_set_level(BOARD_LCD_PCLK, 1);
        esp_rom_delay_us(HALF_CLOCK_US);
        gpio_set_level(BOARD_LCD_PCLK, 0);
    }
    gpio_set_level(BOARD_LCD_CS, 1);
    gpio_set_level(BOARD_LCD_MOSI, 0);
    gpio_set_direction(BOARD_LCD_MOSI, GPIO_MODE_OUTPUT);
    send_byte(false, 0x00);
    return (value >> 1) & 0x7F;
}

board_lcd_chip_t board_lcd_identify(void)
{
    const gpio_num_t pins[] = { BOARD_LCD_CS, BOARD_LCD_PCLK, BOARD_LCD_MOSI, BOARD_LCD_DC };
    gpio_set_level(BOARD_LCD_CS, 1);
    gpio_set_level(BOARD_LCD_PCLK, 0);
    for (size_t i = 0; i < sizeof(pins) / sizeof(pins[0]); i++) {
        gpio_reset_pin(pins[i]);
        gpio_set_level(pins[i], pins[i] == BOARD_LCD_CS);
        gpio_set_direction(pins[i], GPIO_MODE_OUTPUT);
    }

    board_lcd_chip_t chip = BOARD_LCD_UNKNOWN;
    uint8_t key_dd = 0, key_cb = 0, id_hi = 0, id_lo = 0;
    for (int i = 0; i < ID_TRIES && chip == BOARD_LCD_UNKNOWN; i++) {
        write_reg8(REG_READ_INDEX, 0x00);
        write_reg8(0xDD, 0x01);
        write_reg8(0xCB, 0x1C);
        key_dd = read_param(0xDD, 1);
        key_cb = read_param(0xCB, 1);
        write_reg8(REG_READ_INDEX, 0x00);
        if (key_dd == 0x01 && key_cb == 0x1C) {
            chip = BOARD_LCD_ILI9342E;
            break;
        }
        write_reg(0xC8, (const uint8_t[]){ 0xFF, 0x93, 0x42 }, 3);
        id_hi = read_param(0xD3, 2);
        id_lo = read_param(0xD3, 3);
        write_reg8(REG_READ_INDEX, 0x00);
        if (id_hi == (0x93 & 0x7F) && id_lo == 0x42) {
            chip = BOARD_LCD_ILI9342C;
        }
    }
    ESP_LOGI(TAG, "read back DDh %02x, CBh %02x, D3h %02x%02x: %s", key_dd, key_cb, id_hi, id_lo,
             chip == BOARD_LCD_ILI9342E ? "ILI9342E" :
             chip == BOARD_LCD_ILI9342C ? "ILI9342C" : "unknown");

    for (size_t i = 0; i < sizeof(pins) / sizeof(pins[0]); i++) {
        if (pins[i] != BOARD_LCD_CS) {    /* stays high: deselected */
            gpio_reset_pin(pins[i]);
        }
    }
    return chip;
}
