// SPDX-License-Identifier: Apache-2.0
//
// Shared state between the files of this board (not part of the board API).
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "driver/i2c_master.h"
#include "esp_err.h"

/* board_core.c */
i2c_master_bus_handle_t board_i2c_bus(void);

/* board_expander.c: AW9523B, holds the reset lines */
esp_err_t board_expander_init(void);           /* resets touch, amplifier, camera and LCD */
esp_err_t board_expander_reset_lcd(void);

/* board_lcd_id.c: which LCD controller this unit has. Call before the SPI bus is
 * set up, and reset the LCD afterwards. */
typedef enum {
    BOARD_LCD_UNKNOWN,
    BOARD_LCD_ILI9342C,
    BOARD_LCD_ILI9342E,
} board_lcd_chip_t;
board_lcd_chip_t board_lcd_identify(void);

/* board_power.c: AXP2101 */
esp_err_t board_pmic_init(void);
esp_err_t board_pmic_set_backlight(int percent);   /* 0 = off */
/* PWR key interrupt flags since the last call (read and cleared) */
#define BOARD_PWR_IRQ_SHORT   (1u << 3)        /* short press (released before 2.5 s) */
#define BOARD_PWR_IRQ_LONG    (1u << 2)        /* held 2.5 s (still pressed) */
#define BOARD_PWR_IRQ_EDGE    (0x03u)          /* key pressed or released */
uint8_t board_pmic_take_pwr_irq(void);
