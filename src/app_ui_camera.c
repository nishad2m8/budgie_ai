// SPDX-License-Identifier: Apache-2.0
//
// Camera screen: live picture behind the exported controls, shutter, and
// sending the photo (from home: ask about it right away; from chat: attach it
// to the next message). Does nothing on boards without a camera.
//
// The exported screen is created each time it is opened, so a timer looks for
// it by name. The camera itself runs in its own task, because starting it,
// waiting for frames and encoding JPEG are too slow for the LVGL task. Every
// field of `s_cam` is protected by the LVGL lock, which UI callbacks and
// timers already hold. The two frame buffers are swapped by the task only: it
// fills the hidden one without the lock and never writes the visible one.

#include "app_ui_internal.h"

#include <stdlib.h>
#include "app_mem.h"
#include "board.h"
#include "board_camera.h"
#include "budgie_ui.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "app_ui_camera";

#define FIND_PERIOD_MS     100     /* look for a newly opened camera screen */
#define FROZEN_POLL_MS     50
#define FRAME_GAP_MS       10      /* leave time for LVGL to draw */
#define RETRY_MS           100
#define TASK_STACK         (8 * 1024)
#define TASK_PRIO          3       /* below the LVGL task */

static struct {
    lv_obj_t *last_screen;         /* active screen at the last look */
    lv_obj_t *image;               /* live picture, NULL while the screen is closed */
    lv_image_dsc_t frame[2];
    uint8_t front;                 /* frame shown on the screen */
    bool have_frame;               /* `front` holds a picture from this visit */
    bool wanted;                   /* camera screen open: stream */
    bool frozen;                   /* shutter pressed: keep `front` */
    bool encode;                   /* make a JPEG of `front` */
    bool send;                     /* then ask the assistant about it */
    uint8_t *jpeg;                 /* the last photo taken */
    size_t jpeg_len;
    TaskHandle_t task;
} s_cam;

/* ---------- Camera task ---------- */

static void drop_photo(void)
{
    free(s_cam.jpeg);
    s_cam.jpeg = NULL;
    s_cam.jpeg_len = 0;
}

static void encode_photo(const uint16_t *pixels)
{
    uint8_t *jpeg = NULL;
    size_t len = 0;
    esp_err_t err = board_camera_encode_jpeg(pixels, &jpeg, &len);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "photo not encoded: %s", esp_err_to_name(err));
    } else {
        ESP_LOGI(TAG, "photo: %u bytes", (unsigned)len);
    }
    board_display_lock(-1);
    drop_photo();
    s_cam.jpeg = jpeg;
    s_cam.jpeg_len = len;
    s_cam.encode = false;
    board_display_unlock();
}

static void send_photo(void)
{
    board_display_lock(-1);
    s_cam.send = false;
    const app_ui_callbacks_t *cb = app_ui_internal_callbacks();
    /* No text: the assistant asks its own "what is this?" question */
    const assistant_question_t q = { .jpeg = s_cam.jpeg, .jpeg_len = s_cam.jpeg_len, .speak = true };
    esp_err_t err = ESP_ERR_INVALID_STATE;
    const bool have_photo = s_cam.jpeg != NULL;
    if (have_photo && cb->on_ask != NULL) {
        err = cb->on_ask(&q, cb->user_ctx);
    }
    drop_photo();
    board_display_unlock();

    if (err != ESP_OK) {
        /* The exported Send button already shows the thinking pose: replace it */
        const assistant_event_t event = {
            .type = ASSISTANT_EVT_ERROR,
            .mode = ASSISTANT_MODE_TALKING,
            .text = have_photo ? "I'm still busy with the last question. Try again in a moment."
                               : "That photo didn't work. Please take it again.",
        };
        app_ui_post_assistant_event(&event);
    }
}

static void show_frame(uint8_t index)
{
    board_display_lock(-1);
    if (s_cam.image != NULL && !s_cam.frozen) {
        s_cam.front = index;
        s_cam.have_frame = true;
        lv_image_set_src(s_cam.image, &s_cam.frame[index]);
    }
    board_display_unlock();
}

/* Runs until the screen is closed and its photo is handled */
static void stream(void)
{
    for (;;) {
        board_display_lock(-1);
        const bool wanted = s_cam.wanted;
        const bool frozen = s_cam.frozen;
        const bool encode = s_cam.encode;
        const bool send = s_cam.send;
        const uint8_t front = s_cam.front;
        board_display_unlock();

        if (encode) {
            encode_photo((const uint16_t *)s_cam.frame[front].data);
        } else if (send) {
            send_photo();
        } else if (!wanted) {
            return;
        } else if (frozen) {
            vTaskDelay(pdMS_TO_TICKS(FROZEN_POLL_MS));
        } else if (board_camera_read((uint16_t *)s_cam.frame[!front].data) == ESP_OK) {
            show_frame(!front);
            vTaskDelay(pdMS_TO_TICKS(FRAME_GAP_MS));
        } else {
            vTaskDelay(pdMS_TO_TICKS(RETRY_MS));
        }
    }
}

static void camera_task(void *arg)
{
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        board_display_lock(-1);
        const bool wanted = s_cam.wanted;
        board_display_unlock();
        if (!wanted) {
            continue;   /* closed again before the camera started */
        }
        esp_err_t err = board_camera_start();
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "camera start: %s", esp_err_to_name(err));
            app_ui_post_notice("The camera is not working");
            continue;
        }
        stream();
        board_camera_stop();
    }
}

/* ---------- UI (LVGL task) ---------- */

static bool alloc_once(void)
{
    if (s_cam.task != NULL) {
        return true;
    }
    const board_info_t *info = board_get_info();
    const uint32_t stride = info->camera_h_res * sizeof(uint16_t);
    const uint32_t bytes = stride * info->camera_v_res;
    for (int i = 0; i < 2; i++) {
        if (s_cam.frame[i].data == NULL) {
            s_cam.frame[i] = (lv_image_dsc_t) {
                .header = {
                    .magic = LV_IMAGE_HEADER_MAGIC,
                    .cf = LV_COLOR_FORMAT_RGB565,
                    .w = info->camera_h_res,
                    .h = info->camera_v_res,
                    .stride = stride,
                },
                .data_size = bytes,
                .data = app_malloc_large(bytes),
            };
        }
        if (s_cam.frame[i].data == NULL) {
            return false;
        }
    }
    return xTaskCreate(camera_task, "camera", TASK_STACK, NULL, TASK_PRIO, &s_cam.task) == pdPASS;
}

static void view_deleted_cb(lv_event_t *e)
{
    (void)e;
    s_cam.image = NULL;
    s_cam.wanted = false;
    s_cam.frozen = false;
    s_cam.last_screen = NULL;      /* the next screen may get the same address */
}

/* Home's Send button; the export has already gone back to the home screen */
static void send_clicked_cb(lv_event_t *e)
{
    (void)e;
    s_cam.send = true;
}

static void open_view(lv_obj_t *screen, lv_obj_t *view)
{
    if (!alloc_once()) {
        app_ui_internal_toast("Not enough memory for the camera");
        return;
    }
    s_cam.image = lv_image_create(view);
    lv_obj_center(s_cam.image);
    lv_obj_add_event_cb(view, view_deleted_cb, LV_EVENT_DELETE, NULL);
    lv_obj_t *send = lv_obj_find_by_name(screen, "send_btn");
    if (send != NULL) {
        lv_obj_add_event_cb(send, send_clicked_cb, LV_EVENT_CLICKED, NULL);
    }
    s_cam.have_frame = false;
    s_cam.frozen = false;
    s_cam.wanted = true;
    xTaskNotifyGive(s_cam.task);
}

static void find_timer_cb(lv_timer_t *t)
{
    (void)t;
    lv_obj_t *screen = lv_screen_active();
    if (screen == s_cam.last_screen) {
        return;
    }
    s_cam.last_screen = screen;
    lv_obj_t *view = lv_obj_find_by_name(screen, "viewfinder");
    if (view != NULL && s_cam.image == NULL) {
        open_view(screen, view);
    }
}

static void cancel_photo_async(void *arg)
{
    (void)arg;
    lv_subject_set_int(&subject_photo_taken, 0);
}

/* Shutter (1), or delete / send / back (0) */
static void photo_taken_cb(lv_observer_t *observer, lv_subject_t *subject)
{
    (void)observer;
    if (lv_subject_get_int(subject) == 0) {
        s_cam.frozen = false;
    } else if (!s_cam.have_frame) {
        app_ui_internal_toast("The camera is not ready yet");
        lv_async_call(cancel_photo_async, NULL);   /* not from inside this notification */
    } else {
        s_cam.frozen = true;
        s_cam.encode = true;
    }
}

bool ui_camera_get_photo(const uint8_t **jpeg, size_t *len)
{
    *jpeg = s_cam.encode ? NULL : s_cam.jpeg;
    *len = s_cam.encode ? 0 : s_cam.jpeg_len;
    return *jpeg != NULL;
}

void ui_camera_drop_photo(void)
{
    drop_photo();
}

void ui_camera_init(void)
{
    if (!board_get_info()->has_camera) {
        return;
    }
    lv_subject_add_observer(&subject_photo_taken, photo_taken_cb, NULL);
    lv_timer_create(find_timer_cb, FIND_PERIOD_MS, NULL);
}
