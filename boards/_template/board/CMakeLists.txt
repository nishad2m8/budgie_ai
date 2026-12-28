# Component name must stay "board" (the folder name).
idf_component_register(
    SRCS "board_core.c"
    INCLUDE_DIRS "."
    REQUIRES board_api
    PRIV_REQUIRES driver esp_timer)
