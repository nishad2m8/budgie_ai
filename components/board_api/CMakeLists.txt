# Board interface (headers only). The implementation is the "board" component
# in boards/${BOARD}/board, selected by the root CMakeLists.txt.
idf_component_register(
    INCLUDE_DIRS "include"
    REQUIRES esp_common heap lvgl__lvgl)
