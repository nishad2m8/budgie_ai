# Board implementation for the M5Stack CoreS3 Lite.
# Component name is "board" for every board; the root CMakeLists.txt picks
# which boards/<name> folder is added to the build.
idf_component_register(
    SRCS "board_core.c" "board_expander.c" "board_display.c" "board_audio.c" "board_power.c"
         "board_buttons.c" "board_camera.c" "board_lcd_id.c"
    INCLUDE_DIRS "."
    REQUIRES board_api
    PRIV_REQUIRES driver esp_driver_i2c esp_driver_spi esp_driver_i2s esp_driver_gpio
        esp_lcd esp_timer
        espressif__esp_lcd_ili9341 espressif__esp_lcd_touch_ft5x06
        espressif__esp_codec_dev espressif__esp32-camera)
