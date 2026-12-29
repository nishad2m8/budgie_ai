// SPDX-License-Identifier: Apache-2.0
//
// Private interface between the app_ui*.c files.
// Functions without a context note run on the LVGL task only.
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "app_ui.h"
#include "lvgl.h"

/* Sizes in the app_ui*.c files are written for a 480 px wide screen. Smaller
 * screens scale them down; 480 px screens get them unchanged. */
#define UI_DESIGN_WIDTH   480
static inline int32_t ui_px(int32_t px)
{
    return px * LV_HOR_RES / UI_DESIGN_WIDTH;
}
/* Extra touch margin for buttons that got small */
static inline int32_t ui_touch_margin(void)
{
    return LV_HOR_RES < UI_DESIGN_WIDTH ? 8 : 0;
}

/* app_ui.c */
/** Width for a one-line text label in a speech bubble. */
int32_t app_ui_internal_bubble_text_width(lv_obj_t *label);
void app_ui_internal_toast(const char *text);
const app_ui_callbacks_t *app_ui_internal_callbacks(void);

/* app_ui_reply.c: reply bubble scroll and full-reply popup on `home` */
void ui_reply_init(void);
void ui_reply_set(const char *title, const char *text);   /* NULL keeps the current value */
bool ui_reply_popup_open(void);
void ui_reply_close_popup(void);
/** Full-text popup on `screen` (closed by its x or the backdrop); replaces an open one. */
void ui_reply_show_popup(lv_obj_t *screen, const char *title, const char *text);

/* app_ui_history.c: History screen, opened by tapping the idle bubble */
void ui_history_init(void);

/* app_ui_camera.c: camera screen; does nothing on boards without a camera */
void ui_camera_init(void);
/** The photo attached to the chat message (owned by app_ui_camera.c). False if there is none. */
bool ui_camera_get_photo(const uint8_t **jpeg, size_t *len);
void ui_camera_drop_photo(void);

