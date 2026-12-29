/**
 * @file budgie_ui_gen.h
 */

#ifndef LVGL_PRO_BUDGIE_UI_GEN_H
#define LVGL_PRO_BUDGIE_UI_GEN_H

#ifndef UI_SUBJECT_STRING_LENGTH
#define UI_SUBJECT_STRING_LENGTH 256
#endif

#ifdef __cplusplus
extern "C" {
#endif

/*********************
 *      INCLUDES
 *********************/

#ifdef LV_LVGL_H_INCLUDE_SIMPLE
    #include "lvgl.h"
#else
    #include "lvgl/lvgl.h"
#endif

#if defined(LV_USE_XML) && LV_USE_XML
    #include "lv_xml/lv_xml.h"
#endif



/* Prototypes for target functions, needed by responsive const definitions */

void budgie_ui_set_target(uint32_t target);
uint32_t budgie_ui_get_target(void);
bool budgie_ui_check_target(uint32_t target);

/*********************
 *      DEFINES
 *********************/

#define BUDGIE_UI_TARGET_UNDEFINED                (0 << 1)
#define BUDGIE_UI_TARGET_ESP_MOSAICO              (1 << 1)
#define BUDGIE_UI_TARGET_WAVESHARE_C6_AMOLED_216  (1 << 2)
#define BUDGIE_UI_TARGET_M5STACK_CORES3_LITE      (1 << 3)
#define BUDGIE_UI_TARGET_ALL                      0x0FFFFFFF

/* By default compile for all targets, allowing to switch to any targets at runtime */
#ifndef BUDGIE_UI_COMPILE_TARGET
#define BUDGIE_UI_COMPILE_TARGET BUDGIE_UI_TARGET_ALL
#endif

#define BUDGIE_UI_CHECK_COMPILE_TARGET(target) (BUDGIE_UI_COMPILE_TARGET & (target) ? 1 : 0)

/**
 * Screen background
 */
#define COLOR_BG (lv_color_hex(0xf3f5fa))
/**
 * Primary text (brand title)
 */
#define COLOR_TEXT (lv_color_hex(0x0f1f3d))
/**
 * Status icons and status text
 */
#define COLOR_ICON (lv_color_hex(0x4a5578))
/**
 * Secondary text
 */
#define COLOR_MUTED (lv_color_hex(0x6b7590))
/**
 * Thin separators
 */
#define COLOR_DIVIDER (lv_color_hex(0xd5dae5))
/**
 * Inactive wifi bars
 */
#define COLOR_ICON_DIM (lv_color_hex(0xccd2de))
/**
 * Battery fill when low
 */
#define COLOR_BATTERY_LOW (lv_color_hex(0xe5484d))
/**
 * Round action button gradient, left (blue)
 */
#define COLOR_BTN_START (lv_color_hex(0x5b7ff5))
/**
 * Round action button gradient, right (teal)
 */
#define COLOR_BTN_END (lv_color_hex(0x5fd0c2))
/**
 * Soft ring around the round action buttons
 */
#define COLOR_BTN_HALO (lv_color_hex(0xdde6fb))
/**
 * Speech bubble fill
 */
#define COLOR_BUBBLE_BG (lv_color_hex(0xf8faff))
/**
 * Speech bubble outline
 */
#define COLOR_BUBBLE_BORDER (lv_color_hex(0xc9d6f2))
/**
 * Cards, keys and input fields
 */
#define COLOR_CARD (lv_color_hex(0xffffff))
/**
 * Keypad key while pressed
 */
#define COLOR_KEY_PRESSED (lv_color_hex(0xe6eaf2))
/**
 * Keypad function key background
 */
#define COLOR_KEY_FN (lv_color_hex(0xeaeff9))
/**
 * Camera screen background
 */
#define COLOR_CAM_BG (lv_color_hex(0x0e1424))
/**
 * Camera screen round buttons
 */
#define COLOR_CAM_OVERLAY (lv_color_hex(0x1c2438))
/**
 * Disabled button fill
 */
#define COLOR_DISABLED (lv_color_hex(0x8a93ab))
/**
 * Slider / switch / segmented control track
 */
#define COLOR_TRACK (lv_color_hex(0xe3e8f3))
/**
 * Destructive actions (clear history)
 */
#define COLOR_DANGER (lv_color_hex(0xd64545))
/**
 * Soft ring around the red Clear button
 */
#define COLOR_DANGER_HALO (lv_color_hex(0xf7dada))
/**
 * At or below this % the battery turns red
 */
#define BATTERY_LOW_LEVEL (20)
#define MODE_IDLE (0)
#define MODE_LISTENING (1)
#define MODE_THINKING (2)
#define MODE_TALKING (3)
/**
 * Recording stopped and held: mic shows Send, red Clear appears
 */
#define MODE_RECORDED (4)
#define POSE_MODE (0)
/**
 * Hearts: after a spoken reply
 */
#define POSE_LOVE (1)
/**
 * Wing wave: a short hello after the love pose
 */
#define POSE_WAVE (2)
/**
 * Wi-Fi connecting
 */
#define POSE_THINKING (3)
/**
 * Connected: network name
 */
#define POSE_TALKING (4)
/**
 * Connected: IP address and host name
 */
#define POSE_LISTENING (5)
#define ORIGIN_HOME (0)
#define ORIGIN_CHAT (1)
static inline bool camera_hidden() {
    /**
     * Camera buttons: shown on boards with a camera
     */
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ESP_MOSAICO | BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return false;
    /**
     * Camera buttons: hidden, this board has no camera
     */
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_WAVESHARE_C6_AMOLED_216)) return true;

    return 0;
}

#define CAMERA_HIDDEN camera_hidden()
static inline int32_t screen_anim_ms() {
    /**
     * Screen slide (move) transitions
     */
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ESP_MOSAICO | BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 250;
    /**
     * No transitions: each frame is a full 480x480 redraw on the C6, so screens switch instantly
     */
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_WAVESHARE_C6_AMOLED_216)) return 0;

    return 0;
}

#define SCREEN_ANIM_MS screen_anim_ms()
static inline int32_t screen_fade_ms() {
    /**
     * Screen fade transitions
     */
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ESP_MOSAICO | BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 200;
    /**
     * No transitions (instant)
     */
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_WAVESHARE_C6_AMOLED_216)) return 0;

    return 0;
}

#define SCREEN_FADE_MS screen_fade_ms()
static inline int32_t btn_halo_w() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 5;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 8;

    return 0;
}

#define BTN_HALO_W btn_halo_w()
static inline int32_t btn_shadow_w() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 14;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 24;

    return 0;
}

#define BTN_SHADOW_W btn_shadow_w()
static inline int32_t btn_shadow_y() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 3;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 6;

    return 0;
}

#define BTN_SHADOW_Y btn_shadow_y()
static inline int32_t key_radius() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 8;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 14;

    return 0;
}

#define KEY_RADIUS key_radius()
static inline int32_t card_radius() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 14;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 20;

    return 0;
}

#define CARD_RADIUS card_radius()
static inline int32_t slider_knob_pad() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 5;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 7;

    return 0;
}

#define SLIDER_KNOB_PAD slider_knob_pad()
static inline int32_t status_bar_h() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 36;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 64;

    return 0;
}

#define STATUS_BAR_H status_bar_h()
static inline int32_t status_bar_pad() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 8;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 20;

    return 0;
}

#define STATUS_BAR_PAD status_bar_pad()
static inline int32_t status_gap() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 6;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 12;

    return 0;
}

#define STATUS_GAP status_gap()
static inline int32_t wifi_w() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 21;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 28;

    return 0;
}

#define WIFI_W wifi_w()
static inline int32_t wifi_h() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 15;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 20;

    return 0;
}

#define WIFI_H wifi_h()
static inline int32_t status_divider_h() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 16;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 26;

    return 0;
}

#define STATUS_DIVIDER_H status_divider_h()
static inline int32_t bubble_w() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 190;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 300;

    return 0;
}

#define BUBBLE_W bubble_w()
static inline int32_t bubble_tail_x() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 3;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 40;

    return 0;
}

#define BUBBLE_TAIL_X bubble_tail_x()
static inline int32_t bubble_tail_y() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 20;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 3;

    return 0;
}

#define BUBBLE_TAIL_Y bubble_tail_y()
static inline int32_t bubble_body_x() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 10;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 0;

    return 0;
}

#define BUBBLE_BODY_X bubble_body_x()
static inline int32_t bubble_body_y() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 0;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 10;

    return 0;
}

#define BUBBLE_BODY_Y bubble_body_y()
static inline int32_t bubble_body_w() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 180;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 300;

    return 0;
}

#define BUBBLE_BODY_W bubble_body_w()
static inline int32_t bubble_radius() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 18;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 32;

    return 0;
}

#define BUBBLE_RADIUS bubble_radius()
static inline int32_t bubble_pad_hor() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 8;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 20;

    return 0;
}

#define BUBBLE_PAD_HOR bubble_pad_hor()
static inline int32_t bubble_pad_ver() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 9;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 14;

    return 0;
}

#define BUBBLE_PAD_VER bubble_pad_ver()
static inline int32_t bubble_pad_row() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 2;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 4;

    return 0;
}

#define BUBBLE_PAD_ROW bubble_pad_row()
static inline int32_t mic_live_w() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 9;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 14;

    return 0;
}

#define MIC_LIVE_W mic_live_w()
static inline int32_t side_btn_size() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 44;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 64;

    return 0;
}

#define SIDE_BTN_SIZE side_btn_size()
static inline int32_t clear_btn_halo_w() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 3;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 4;

    return 0;
}

#define CLEAR_BTN_HALO_W clear_btn_halo_w()
static inline int32_t home_subtitle_y() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 38;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 62;

    return 0;
}

#define HOME_SUBTITLE_Y home_subtitle_y()
static inline int32_t budgie_w() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 120;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 229;

    return 0;
}

#define BUDGIE_W budgie_w()
static inline int32_t budgie_h() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 117;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 224;

    return 0;
}

#define BUDGIE_H budgie_h()
static inline int32_t budgie_x() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return -96;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return -20;

    return 0;
}

#define BUDGIE_X budgie_x()
static inline int32_t budgie_y() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 52;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 104;

    return 0;
}

#define BUDGIE_Y budgie_y()
static inline int32_t home_bubble_x() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 55;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 0;

    return 0;
}

#define HOME_BUBBLE_X home_bubble_x()
static inline int32_t home_bubble_y() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 82;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 238;

    return 0;
}

#define HOME_BUBBLE_Y home_bubble_y()
static inline int32_t clear_btn_size() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 30;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 40;

    return 0;
}

#define CLEAR_BTN_SIZE clear_btn_size()
static inline int32_t clear_btn_x() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 278;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 142;

    return 0;
}

#define CLEAR_BTN_X clear_btn_x()
static inline int32_t clear_btn_y() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 68;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 228;

    return 0;
}

#define CLEAR_BTN_Y clear_btn_y()
static inline int32_t actions_y() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 168;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 336;

    return 0;
}

#define ACTIONS_Y actions_y()
static inline int32_t actions_pad() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 10;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 16;

    return 0;
}

#define ACTIONS_PAD actions_pad()
static inline int32_t actions_gap() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 32;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 40;

    return 0;
}

#define ACTIONS_GAP actions_gap()
static inline int32_t mic_btn_size() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 52;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 84;

    return 0;
}

#define MIC_BTN_SIZE mic_btn_size()
static inline int32_t mic_icon_size() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 26;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 40;

    return 0;
}

#define MIC_ICON_SIZE mic_icon_size()
static inline int32_t stop_size() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 16;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 24;

    return 0;
}

#define STOP_SIZE stop_size()
static inline int32_t stop_radius() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 4;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 6;

    return 0;
}

#define STOP_RADIUS stop_radius()
static inline int32_t back_btn_size() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 32;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 44;

    return 0;
}

#define BACK_BTN_SIZE back_btn_size()
static inline int32_t back_btn_x() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 4;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 8;

    return 0;
}

#define BACK_BTN_X back_btn_x()
static inline int32_t back_btn_y() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 1;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 6;

    return 0;
}

#define BACK_BTN_Y back_btn_y()
static inline int32_t header_title_y() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 9;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 16;

    return 0;
}

#define HEADER_TITLE_Y header_title_y()
static inline int32_t chat_card_radius() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 12;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 20;

    return 0;
}

#define CHAT_CARD_RADIUS chat_card_radius()
static inline int32_t chat_input_w() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 270;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 392;

    return 0;
}

#define CHAT_INPUT_W chat_input_w()
static inline int32_t chat_x() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 8;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 16;

    return 0;
}

#define CHAT_X chat_x()
static inline int32_t chat_card_y() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 34;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 60;

    return 0;
}

#define CHAT_CARD_Y chat_card_y()
static inline int32_t chat_card_w() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 304;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 448;

    return 0;
}

#define CHAT_CARD_W chat_card_w()
static inline int32_t chat_card_h() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 44;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 132;

    return 0;
}

#define CHAT_CARD_H chat_card_h()
static inline int32_t chat_card_pad() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 5;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 12;

    return 0;
}

#define CHAT_CARD_PAD chat_card_pad()
static inline int32_t chat_card_gap() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 8;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 12;

    return 0;
}

#define CHAT_CARD_GAP chat_card_gap()
static inline int32_t chat_text_pad_top() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 0;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 4;

    return 0;
}

#define CHAT_TEXT_PAD_TOP chat_text_pad_top()
static inline int32_t chat_line_space() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 1;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 4;

    return 0;
}

#define CHAT_LINE_SPACE chat_line_space()
static inline int32_t chat_input_y() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 81;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 200;

    return 0;
}

#define CHAT_INPUT_Y chat_input_y()
static inline int32_t chat_input_h() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 28;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 48;

    return 0;
}

#define CHAT_INPUT_H chat_input_h()
static inline int32_t chat_input_radius() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 14;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 24;

    return 0;
}

#define CHAT_INPUT_RADIUS chat_input_radius()
static inline int32_t chat_input_pad_hor() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 12;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 18;

    return 0;
}

#define CHAT_INPUT_PAD_HOR chat_input_pad_hor()
static inline int32_t chat_input_pad_ver() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 5;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 12;

    return 0;
}

#define CHAT_INPUT_PAD_VER chat_input_pad_ver()
static inline int32_t attach_x() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 284;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 416;

    return 0;
}

#define ATTACH_X attach_x()
static inline int32_t attach_size() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 28;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 48;

    return 0;
}

#define ATTACH_SIZE attach_size()
static inline int32_t photo_tile_radius() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 8;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 14;

    return 0;
}

#define PHOTO_TILE_RADIUS photo_tile_radius()
static inline int32_t photo_remove_x() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 300;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 450;

    return 0;
}

#define PHOTO_REMOVE_X photo_remove_x()
static inline int32_t photo_remove_y() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 74;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 192;

    return 0;
}

#define PHOTO_REMOVE_Y photo_remove_y()
static inline int32_t photo_remove_size() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 18;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 22;

    return 0;
}

#define PHOTO_REMOVE_SIZE photo_remove_size()
static inline int32_t keypad_x() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 8;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 12;

    return 0;
}

#define KEYPAD_X keypad_x()
static inline int32_t keypad_y() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 112;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 256;

    return 0;
}

#define KEYPAD_Y keypad_y()
static inline int32_t keypad_w() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 304;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 456;

    return 0;
}

#define KEYPAD_W keypad_w()
static inline int32_t keypad_h() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 124;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 212;

    return 0;
}

#define KEYPAD_H keypad_h()
static inline int32_t key_gap() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 4;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 8;

    return 0;
}

#define KEY_GAP key_gap()
static inline int32_t key_w() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 73;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 108;

    return 0;
}

#define KEY_W key_w()
static inline int32_t key_h() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 28;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 47;

    return 0;
}

#define KEY_H key_h()
static inline int32_t key_space_w() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 150;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 224;

    return 0;
}

#define KEY_SPACE_W key_space_w()
static inline int32_t key_digit_x() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return -5;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return -8;

    return 0;
}

#define KEY_DIGIT_X key_digit_x()
static inline int32_t key_digit_y() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 1;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 3;

    return 0;
}

#define KEY_DIGIT_Y key_digit_y()
static inline int32_t key_send_gap() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 4;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 6;

    return 0;
}

#define KEY_SEND_GAP key_send_gap()
static inline int32_t pill_pad_hor() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 12;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 16;

    return 0;
}

#define PILL_PAD_HOR pill_pad_hor()
static inline int32_t pill_pad_ver() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 7;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 10;

    return 0;
}

#define PILL_PAD_VER pill_pad_ver()
static inline int32_t support_pad_hor() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 12;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 18;

    return 0;
}

#define SUPPORT_PAD_HOR support_pad_hor()
static inline int32_t settings_list_y() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 34;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 56;

    return 0;
}

#define SETTINGS_LIST_Y settings_list_y()
static inline int32_t settings_list_h() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 206;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 424;

    return 0;
}

#define SETTINGS_LIST_H settings_list_h()
static inline int32_t settings_pad_hor() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 8;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 16;

    return 0;
}

#define SETTINGS_PAD_HOR settings_pad_hor()
static inline int32_t settings_pad_bottom() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 14;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 24;

    return 0;
}

#define SETTINGS_PAD_BOTTOM settings_pad_bottom()
static inline int32_t settings_pad_row() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 6;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 8;

    return 0;
}

#define SETTINGS_PAD_ROW settings_pad_row()
static inline int32_t switch_w() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 42;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 52;

    return 0;
}

#define SWITCH_W switch_w()
static inline int32_t switch_h() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 24;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 30;

    return 0;
}

#define SWITCH_H switch_h()
static inline int32_t popup_w() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 250;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 300;

    return 0;
}

#define POPUP_W popup_w()
static inline int32_t popup_radius() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 16;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 24;

    return 0;
}

#define POPUP_RADIUS popup_radius()
static inline int32_t popup_pad_hor() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 14;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 24;

    return 0;
}

#define POPUP_PAD_HOR popup_pad_hor()
static inline int32_t popup_pad_top() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 8;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 22;

    return 0;
}

#define POPUP_PAD_TOP popup_pad_top()
static inline int32_t popup_pad_bottom() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 8;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 20;

    return 0;
}

#define POPUP_PAD_BOTTOM popup_pad_bottom()
static inline int32_t popup_pad_row() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 2;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 6;

    return 0;
}

#define POPUP_PAD_ROW popup_pad_row()
static inline int32_t popup_text_gap() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 3;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 10;

    return 0;
}

#define POPUP_TEXT_GAP popup_text_gap()
static inline int32_t support_qr_size() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 114;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 180;

    return 0;
}

#define SUPPORT_QR_SIZE support_qr_size()
static inline int32_t popup_url_gap() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 2;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 6;

    return 0;
}

#define POPUP_URL_GAP popup_url_gap()
static inline int32_t popup_btn_h() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 30;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 44;

    return 0;
}

#define POPUP_BTN_H popup_btn_h()
static inline int32_t popup_btn_gap() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 4;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 12;

    return 0;
}

#define POPUP_BTN_GAP popup_btn_gap()
static inline int32_t row_pad_hor() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 12;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 16;

    return 0;
}

#define ROW_PAD_HOR row_pad_hor()
static inline int32_t row_pad_ver() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 9;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 14;

    return 0;
}

#define ROW_PAD_VER row_pad_ver()
static inline int32_t choice_gap() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 6;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 10;

    return 0;
}

#define CHOICE_GAP choice_gap()
static inline int32_t slider_pad_bottom() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 14;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 20;

    return 0;
}

#define SLIDER_PAD_BOTTOM slider_pad_bottom()
static inline int32_t slider_pad_row() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 10;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 14;

    return 0;
}

#define SLIDER_PAD_ROW slider_pad_row()
static inline int32_t option_h() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 30;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 40;

    return 0;
}

#define OPTION_H option_h()
static inline int32_t cam_view_x() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return -36;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 0;

    return 0;
}

#define CAM_VIEW_X cam_view_x()
static inline int32_t shutter_ring_w() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 3;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 4;

    return 0;
}

#define SHUTTER_RING_W shutter_ring_w()
static inline int32_t shutter_ring_pad() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 3;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 5;

    return 0;
}

#define SHUTTER_RING_PAD shutter_ring_pad()
static inline int32_t cam_frame_size() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 140;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 216;

    return 0;
}

#define CAM_FRAME_SIZE cam_frame_size()
static inline int32_t cam_frame_y() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 4;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return -36;

    return 0;
}

#define CAM_FRAME_Y cam_frame_y()
static inline int32_t cam_corner_len() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 22;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 32;

    return 0;
}

#define CAM_CORNER_LEN cam_corner_len()
static inline int32_t cam_corner_w() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 3;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 4;

    return 0;
}

#define CAM_CORNER_W cam_corner_w()
static inline int32_t cam_chip_y() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 38;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 74;

    return 0;
}

#define CAM_CHIP_Y cam_chip_y()
static inline int32_t cam_hint_y() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return -6;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return -124;

    return 0;
}

#define CAM_HINT_Y cam_hint_y()
static inline int32_t cam_btn_size() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 40;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 60;

    return 0;
}

#define CAM_BTN_SIZE cam_btn_size()
static inline int32_t cam_delete_x() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 124;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return -132;

    return 0;
}

#define CAM_DELETE_X cam_delete_x()
static inline int32_t cam_delete_y() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return -28;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return -42;

    return 0;
}

#define CAM_DELETE_Y cam_delete_y()
static inline int32_t shutter_size() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 48;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 68;

    return 0;
}

#define SHUTTER_SIZE shutter_size()
static inline int32_t shutter_x() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 124;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 0;

    return 0;
}

#define SHUTTER_X shutter_x()
static inline int32_t shutter_y() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return -96;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return -38;

    return 0;
}

#define SHUTTER_Y shutter_y()
static inline int32_t cam_send_x() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return 124;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return 132;

    return 0;
}

#define CAM_SEND_X cam_send_x()
static inline int32_t cam_send_y() {
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_M5STACK_CORES3_LITE)) return -172;
    if (budgie_ui_check_target(BUDGIE_UI_TARGET_ALL)) return -42;

    return 0;
}

#define CAM_SEND_Y cam_send_y()


#ifndef LV_XML_EVAL_STRING_BUF_SIZE
    #define LV_XML_EVAL_STRING_BUF_SIZE 256
#endif

/**
 * Animation path of a style transition with a `bezier(…)` easing. The control
 * points come from the transition descriptor's `user_data`, as a transition
 * descriptor cannot store animation parameters itself.
 */
static inline int32_t budgie_ui_style_transition_bezier_path_helper(const lv_anim_t * a)
{
    const lv_anim_bezier3_para_t * para = (const lv_anim_bezier3_para_t *)lv_anim_get_user_data(a);
    if(para == NULL) return lv_anim_path_linear(a);

    lv_anim_t a_tmp = *a;
    lv_anim_set_bezier3_param(&a_tmp, para->x1, para->y1, para->x2, para->y2);
    return lv_anim_path_custom_bezier3(&a_tmp);
}

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 * GLOBAL VARIABLES
 **********************/

/*-------------------
 * Permanent screens
 *------------------*/

extern lv_obj_t * chat;
extern lv_obj_t * home;

/*----------------
 * Global styles
 *----------------*/

extern lv_style_t style_status_text;
extern lv_style_t style_round_btn;
extern lv_style_t style_round_btn_pressed;
extern lv_style_t style_key;
extern lv_style_t style_key_pressed;
extern lv_style_t style_key_fn;
extern lv_style_t style_settings_card;
extern lv_style_t style_section_title;
extern lv_style_t style_row_divider;
extern lv_style_t style_switch_track;
extern lv_style_t style_switch_on;
extern lv_style_t style_switch_knob;
extern lv_style_t style_slider_track;
extern lv_style_t style_slider_fill;
extern lv_style_t style_slider_knob;
extern lv_style_t style_round_btn_disabled;

/*----------------
 * Fonts
 *----------------*/

/* Targets: m5stack_cores3_lite */
extern lv_font_t * font_title;
extern lv_font_t * font_status;
extern lv_font_t * font_body;
extern lv_font_t * font_bubble_title;
extern lv_font_t * font_bubble_text;
extern lv_font_t * font_key_digit;
extern lv_font_t * font_row_title;
/* Targets: any */









/*----------------
 * Images
 *----------------*/

/* Targets: m5stack_cores3_lite */
extern const void * img_wifi_0;
extern const void * img_wifi_1;
extern const void * img_wifi_2;
extern const void * img_wifi_3;
extern const void * img_budgie_idle;
extern const void * img_budgie_listening;
extern const void * img_budgie_thinking;
extern const void * img_budgie_talking;
extern const void * img_budgie_love;
extern const void * img_budgie_wave;
extern const void * img_budgie_avatar;
extern const void * img_icon_mic;
extern const void * img_icon_camera;
extern const void * img_icon_keyboard;
extern const void * img_icon_settings;
extern const void * img_icon_back;
extern const void * img_icon_back_light;
extern const void * img_icon_photo;
extern const void * img_icon_camera_small;
extern const void * img_icon_close_small;
extern const void * img_icon_backspace;
extern const void * img_icon_close;
extern const void * img_icon_send;
extern const void * img_icon_send_large;
/* Targets: any */
extern const void * img_wifi_0;
extern const void * img_wifi_1;
extern const void * img_wifi_2;
extern const void * img_wifi_3;
extern const void * img_battery_frame;
extern const void * img_budgie_idle;
extern const void * img_budgie_listening;
extern const void * img_budgie_thinking;
extern const void * img_budgie_talking;
extern const void * img_budgie_love;
extern const void * img_budgie_wave;
extern const void * img_budgie_avatar;
extern const void * img_icon_mic;
extern const void * img_icon_camera;
extern const void * img_icon_keyboard;
extern const void * img_icon_settings;
extern const void * img_icon_back;
extern const void * img_icon_back_light;
extern const void * img_icon_photo;
extern const void * img_icon_camera_small;
extern const void * img_icon_close_small;
extern const void * img_icon_backspace;
extern const void * img_icon_close;
extern const void * img_icon_send;
extern const void * img_icon_send_large;

/*----------------
 * Subjects
 *----------------*/

extern lv_subject_t subject_wifi_level;
extern lv_subject_t subject_battery;
extern lv_subject_t subject_time;
extern lv_subject_t subject_budgie_mode;
extern lv_subject_t subject_budgie_pose;
extern lv_subject_t subject_photo_taken;
extern lv_subject_t subject_camera_origin;
extern lv_subject_t subject_chat_has_photo;
extern lv_subject_t subject_volume;
extern lv_subject_t subject_chirps;
extern lv_subject_t subject_brightness;
extern lv_subject_t subject_screen_timeout;
extern lv_subject_t subject_clock_format;
extern lv_subject_t subject_kid_safe;
extern lv_subject_t subject_wifi_name;
extern lv_subject_t subject_web_url;
extern lv_subject_t subject_hostname;
extern lv_subject_t subject_app_version;
extern lv_subject_t subject_show_support;

/**********************
 * GLOBAL PROTOTYPES
 **********************/

/*----------------
 * Event Callbacks
 *----------------*/

void chat_t9_key_cb(lv_event_t * e);
void chat_screen_load_cb(lv_event_t * e);
void chat_backspace_cb(lv_event_t * e);
void chat_case_cb(lv_event_t * e);
void chat_mode_cb(lv_event_t * e);
void chat_space_cb(lv_event_t * e);
void chat_clear_cb(lv_event_t * e);
void chat_send_cb(lv_event_t * e);
void budgie_tap_cb(lv_event_t * e);
void home_clear_cb(lv_event_t * e);
void home_mic_cb(lv_event_t * e);
void settings_clear_history_cb(lv_event_t * e);
void settings_power_off_cb(lv_event_t * e);

/*----------------
 * Easing Callbacks
 *----------------*/

/**
 * Initialize the component library
 */

void budgie_ui_init_gen(const char * asset_path);

/**********************
 *      MACROS
 **********************/

/**********************
 *   POST INCLUDES
 **********************/

/*Include all the widgets, components and screens of this library*/
#include "components/settings_choice_gen.h"
#include "components/settings_option_gen.h"
#include "components/settings_row_gen.h"
#include "components/settings_slider_gen.h"
#include "components/speech_bubble_gen.h"
#include "components/status_bar_gen.h"
#include "components/t9_key_gen.h"
#include "screens/camera_gen.h"
#include "screens/chat_gen.h"
#include "screens/home_gen.h"
#include "screens/settings_gen.h"

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*LVGL_PRO_BUDGIE_UI_GEN_H*/