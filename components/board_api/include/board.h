// SPDX-License-Identifier: Apache-2.0
//
// Board interface. Every board in boards/<name>/board implements this file;
// the application (src/, components/) only ever includes board.h, board_audio.h
// and board_camera.h, never a GPIO number or a chip driver.
//
// Call order: board_init() first, then any other function.
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---------- Description / limits ---------- */

typedef struct {
    const char *name;            /* human readable, shown on the web page */
    uint16_t lcd_h_res;
    uint16_t lcd_v_res;
    bool has_battery;            /* board_power_read_battery() can succeed */
    bool can_power_off;          /* board_power_off() may cut power on battery */
    bool has_talk_button;        /* a physical push-to-talk key exists */
    bool has_camera;             /* board_camera.h works */
    uint16_t camera_h_res;       /* camera frame size; 0 without a camera */
    uint16_t camera_v_res;
    /* Memory profile: boards without PSRAM use smaller buffers */
    uint32_t audio_record_rate;  /* microphone rate (Hz) */
    uint32_t audio_max_record_ms;/* recording buffer length */
    bool audio_compress;         /* store recordings as IMA ADPCM (4x smaller RAM) */
    uint8_t history_turns_max;   /* chat turns kept in RAM (<= APP_CONFIG_HISTORY_TURNS_MAX) */
} board_info_t;

const board_info_t *board_get_info(void);

/** Shared buses, power rails and PMIC. Must run before anything else. */
esp_err_t board_init(void);

/* ---------- Display (LVGL) ---------- */

/** Panel, touch and LVGL task. Returns the LVGL display or NULL. */
lv_display_t *board_display_start(void);

/** Take the LVGL lock. timeout_ms < 0 waits forever. */
bool board_display_lock(int timeout_ms);
void board_display_unlock(void);

/** 0 = dark (panel stays on), 100 = full brightness. */
esp_err_t board_display_brightness_set(int percent);

/* ---------- Buttons ---------- */

typedef enum {
    BOARD_BTN_TALK_DOWN = 0,     /* push-to-talk pressed */
    BOARD_BTN_TALK_UP,           /* push-to-talk released (any press length) */
    BOARD_BTN_BACK_CLICK,        /* "wake / cancel / home" key, short */
    BOARD_BTN_BACK_LONG,         /* same key held */
    BOARD_BTN_POWER_HOLD,        /* power key held: the user asks for a clean power-off */
} board_button_event_t;

typedef void (*board_buttons_cb_t)(board_button_event_t event, void *user_ctx);

/** Start the board's keys. Callbacks run in a driver task; keep them short. */
esp_err_t board_buttons_start(board_buttons_cb_t cb, void *user_ctx);

/* ---------- Power ---------- */

typedef struct {
    int percent;                 /* 0..100 state of charge */
    int voltage_mv;
    int current_ma;              /* > 0 while charging, 0 if unknown */
    bool charging;
} board_battery_t;

/** ESP_ERR_NOT_FOUND / ESP_ERR_NOT_SUPPORTED when there is no battery. */
esp_err_t board_power_read_battery(board_battery_t *out);

/**
 * Request shutdown. @p before_off runs first (stop audio, blank the display).
 * Returns only if power stays on (e.g. USB connected): ESP_ERR_INVALID_STATE.
 */
esp_err_t board_power_off(void (*before_off)(void));

#ifdef __cplusplus
}
#endif
