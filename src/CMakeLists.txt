# LVGL Pro project: designed and exported with the LVGL Editor in ui/budgie_ui.
# Its sources are compiled here, so re-exporting needs no change to this file.
# (ui/budgie_ui/CMakeLists.txt is generated and used by the Editor simulator only.)
set(BUDGIE_UI_DIR "${CMAKE_CURRENT_LIST_DIR}/../ui/budgie_ui")
set(LV_EDITOR_PROJECT_SOURCES)
include("${BUDGIE_UI_DIR}/user_config.cmake")      # hand-written sources (src/)
include("${BUDGIE_UI_DIR}/file_list_gen.cmake")    # Editor-generated sources

# Application (board independent). PlatformIO builds this folder as "main".
idf_component_register(
    SRCS "main.c" "app_ui.c" "assistant.c" "chat_history.c" "text_ascii.c"
         "app_ui_reply.c" "app_ui_history.c" "app_ui_camera.c"
         ${LV_EDITOR_PROJECT_SOURCES}
    INCLUDE_DIRS "." "${BUDGIE_UI_DIR}" "${BUDGIE_UI_DIR}/src"
    REQUIRES board_api board
        app_config ai_client audio_io wifi_manager web_config lvgl__lvgl
        freertos nvs_flash
    PRIV_REQUIRES esp_timer esp_netif esp_app_format lwip heap)

# LV_LVGL_H_INCLUDE_SIMPLE: include "lvgl.h" (ESP-IDF component layout).
# BUDGIE_CHAT_EXTERNAL_SEND: the application implements budgie_chat_on_send().
target_compile_definitions(${COMPONENT_LIB} PUBLIC LV_LVGL_H_INCLUDE_SIMPLE BUDGIE_CHAT_EXTERNAL_SEND)
# Editor output is kept verbatim; silence warnings that are not ours to fix.
set_source_files_properties(${LV_EDITOR_PROJECT_SOURCES} PROPERTIES COMPILE_OPTIONS
    "-Wno-unused-variable;-Wno-unused-but-set-variable;-Wno-unused-function")
