# Budgie AI - multi-board PlatformIO / ESP-IDF project.
#
# The board is chosen with -DBOARD=<folder in boards/> (platformio.ini sets it
# per environment). That folder supplies:
#   boards/<BOARD>/board/          the "board" component (implements board.h)
#   boards/<BOARD>/sdkconfig.board board Kconfig values (target, flash, memory)
#   boards/<BOARD>/partitions.csv  partition table
#   boards/<BOARD>/dependencies.lock  driver versions (written by the build)
# and selects the LVGL Pro target of the same name in ui/budgie_ui/project.xml
# (override with -DBUDGIE_UI_TARGET=<target name>).
cmake_minimum_required(VERSION 3.16)

if(NOT BOARD)
    set(BOARD "waveshare_c6_amoled_216")
endif()
set(BOARD_DIR "${CMAKE_CURRENT_LIST_DIR}/boards/${BOARD}")
if(NOT EXISTS "${BOARD_DIR}/board/CMakeLists.txt")
    message(FATAL_ERROR "Unknown BOARD '${BOARD}': ${BOARD_DIR}/board/CMakeLists.txt not found")
endif()
message(STATUS "Budgie board: ${BOARD}")

# PlatformIO passes its own EXTRA_COMPONENT_DIRS on the command line; append.
list(APPEND EXTRA_COMPONENT_DIRS "${BOARD_DIR}")
set(SDKCONFIG_DEFAULTS "${CMAKE_CURRENT_LIST_DIR}/sdkconfig.defaults;${BOARD_DIR}/sdkconfig.board")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

# Boards use different drivers and chips, so each keeps its own component versions
idf_build_set_property(DEPENDENCIES_LOCK "${BOARD_DIR}/dependencies.lock")

# Compile only this board's UI target (views, styles and assets of other targets are left out)
if(NOT BUDGIE_UI_TARGET)
    set(BUDGIE_UI_TARGET "${BOARD}")
endif()
string(TOUPPER "${BUDGIE_UI_TARGET}" BUDGIE_UI_TARGET_UPPER)
idf_build_set_property(COMPILE_DEFINITIONS
    "BUDGIE_UI_COMPILE_TARGET=BUDGIE_UI_TARGET_${BUDGIE_UI_TARGET_UPPER}" APPEND)
message(STATUS "Budgie UI target: ${BUDGIE_UI_TARGET}")

project(budgie_ai VERSION 1.0.0)
