// SPDX-License-Identifier: Apache-2.0
//
// Keys on this board:
//   BOOT (GPIO9)     -> push-to-talk (TALK_DOWN / TALK_UP)
//   PWR  (AXP2101)   -> short press  = BACK_CLICK (wake / cancel / home)
//                       hold 4 s     = POWER_HOLD (clean software power-off)
//                       hold 6 s     = hardware power off (PMIC, if the firmware hangs)
//                       press when off = power on (PMIC)
// GPIO9 is a strapping pin; it is only read as a pulled-up input, so holding
// BOOT while plugging in USB still enters ROM download mode.

#include "board.h"
#include "board_internal.h"
#include "board_pins.h"

#include <stdint.h>
#include "button_gpio.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "iot_button.h"

static const char *TAG = "board_buttons";

#define PWR_POLL_MS       100
#define PWR_TASK_STACK    2560
#define PWR_LONG_IRQ_MS   2500    /* PMIC long-press flag (board_power.c) */
#define PWR_OFF_HOLD_MS   4000    /* hold time for a clean power-off */
#define PWR_SHORT_AFTER_HOLD_US (1000 * 1000)   /* a release "short" flag after a hold is not a click */

static struct {
    board_buttons_cb_t cb;
    void *user_ctx;
    button_handle_t boot;
} s_btn;

static void emit_cb(void *button_handle, void *user_data)
{
    if (s_btn.cb != NULL) {
        s_btn.cb((board_button_event_t)(intptr_t)user_data, s_btn.user_ctx);
    }
}

/*
 * PWR key timing. The PMIC reports "long" 2.5 s after the press; from then on
 * any edge means the key was released. Still held at 4 s -> POWER_HOLD.
 * Polled every PWR_POLL_MS, so an edge seen before "long" (the press itself)
 * is always cleared long before the long-press flag arrives.
 */
static void pwr_task(void *arg)
{
    bool holding = false;          /* long-press flag seen, key still down */
    int64_t pressed_at = 0;
    int64_t ignore_short_until = 0;
    for (;;) {
        const uint8_t irq = board_pmic_take_pwr_irq();
        const int64_t now = esp_timer_get_time();

        if (holding) {
            if (irq & BOARD_PWR_IRQ_EDGE) {
                holding = false;   /* released between 2.5 s and 4 s: do nothing */
                ignore_short_until = now + PWR_SHORT_AFTER_HOLD_US;
            } else if (now - pressed_at >= PWR_OFF_HOLD_MS * 1000LL) {
                holding = false;
                ignore_short_until = now + PWR_SHORT_AFTER_HOLD_US;
                ESP_LOGI(TAG, "PWR held %d s", PWR_OFF_HOLD_MS / 1000);
                s_btn.cb(BOARD_BTN_POWER_HOLD, s_btn.user_ctx);
            }
        } else if (irq & BOARD_PWR_IRQ_LONG) {
            holding = true;
            pressed_at = now - PWR_LONG_IRQ_MS * 1000LL;
            if (irq & BOARD_PWR_IRQ_EDGE) {
                holding = false;   /* released right at 2.5 s */
                ignore_short_until = now + PWR_SHORT_AFTER_HOLD_US;
            }
        } else if ((irq & BOARD_PWR_IRQ_SHORT) && now >= ignore_short_until) {
            s_btn.cb(BOARD_BTN_BACK_CLICK, s_btn.user_ctx);
        }
        vTaskDelay(pdMS_TO_TICKS(PWR_POLL_MS));
    }
}

esp_err_t board_buttons_start(board_buttons_cb_t cb, void *user_ctx)
{
    ESP_RETURN_ON_FALSE(s_btn.boot == NULL, ESP_ERR_INVALID_STATE, TAG, "already started");
    s_btn.cb = cb;
    s_btn.user_ctx = user_ctx;

    const button_config_t cfg = { 0 };
    const button_gpio_config_t gpio = {
        .gpio_num = BOARD_BOOT_KEY,
        .active_level = 0,
    };
    ESP_RETURN_ON_ERROR(iot_button_new_gpio_device(&cfg, &gpio, &s_btn.boot), TAG, "boot key");
    ESP_RETURN_ON_ERROR(iot_button_register_cb(s_btn.boot, BUTTON_PRESS_DOWN, NULL, emit_cb,
                        (void *)(intptr_t)BOARD_BTN_TALK_DOWN), TAG, "down");
    ESP_RETURN_ON_ERROR(iot_button_register_cb(s_btn.boot, BUTTON_PRESS_UP, NULL, emit_cb,
                        (void *)(intptr_t)BOARD_BTN_TALK_UP), TAG, "up");

    if (xTaskCreate(pwr_task, "pwr_key", PWR_TASK_STACK, NULL, 3, NULL) != pdPASS) {
        ESP_LOGW(TAG, "PWR key task not started");
    }
    return ESP_OK;
}
