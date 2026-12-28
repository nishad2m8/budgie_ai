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

/* board_power.c: AXP2101 */
esp_err_t board_pmic_init(void);
esp_err_t board_pmic_set_aldo3(bool on);       /* AMOLED supply, used as panel reset */
/* PWR key interrupt flags since the last call (read and cleared) */
#define BOARD_PWR_IRQ_SHORT   (1u << 3)        /* short press (released before 2.5 s) */
#define BOARD_PWR_IRQ_LONG    (1u << 2)        /* held 2.5 s (still pressed) */
#define BOARD_PWR_IRQ_EDGE    (0x03u)          /* key pressed or released */
uint8_t board_pmic_take_pwr_irq(void);
