# Board implementation for the Waveshare ESP32-C6-Touch-AMOLED-2.16.
# Component name is "board" for every board; the root CMakeLists.txt picks
# which boards/<name> folder is added to the build.
idf_component_register(
    SRCS "board_core.c" "board_display.c" "board_audio.c" "board_power.c" "board_buttons.c"
    INCLUDE_DIRS "."
    REQUIRES board_api
    PRIV_REQUIRES driver esp_driver_i2c esp_driver_spi esp_driver_i2s esp_driver_gpio
        esp_lcd esp_timer
        espressif__esp_lcd_sh8601 waveshare__esp_lcd_touch_cst9217
        espressif__esp_codec_dev espressif__button)
