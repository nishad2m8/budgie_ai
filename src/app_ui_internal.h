// SPDX-License-Identifier: Apache-2.0
//
// Private interface between app_ui.c, app_ui_reply.c and app_ui_history.c.
// Functions without a context note run on the LVGL task only.
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "app_ui.h"
#include "lvgl.h"

/* app_ui.c */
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

