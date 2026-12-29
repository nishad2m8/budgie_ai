# Adding a board

The app code in `src/` and `components/` never changes for a new board.
Everything about the hardware lives in `boards/<board>/`.

## 1. Copy the template

```sh
cp -r boards/_template boards/my_board
```

```
boards/my_board/
├── sdkconfig.board        # target, flash size, PSRAM, memory tuning
├── partitions.csv
└── board/                 # the "board" component (keep this folder name)
    ├── CMakeLists.txt
    ├── idf_component.yml  # display / touch / codec driver components
    ├── board_pins.h       # every GPIO
    └── board_core.c       # stubs for every function in board.h, board_audio.h, board_camera.h
```

In `sdkconfig.board`, set `CONFIG_PARTITION_TABLE_CUSTOM_FILENAME` to
`"boards/my_board/partitions.csv"`.

## 2. Add a PlatformIO environment

```ini
[env:my_board]
board = esp32-s3-devkitc-1                 ; any PlatformIO board with the same MCU
board_build.cmake_extra_args = -DBOARD=my_board
board_build.partitions = boards/my_board/partitions.csv
board_upload.flash_size = 16MB
```

`-DBOARD=` must match the folder name. The root `CMakeLists.txt` adds
`boards/my_board` to the build and applies `sdkconfig.defaults` followed by
`boards/my_board/sdkconfig.board`.

## 3. Implement the interface, in this order

| Step | Functions (`components/board_api/include/`) | Check |
| --- | --- | --- |
| 1 | `board_get_info`, `board_init` | boots, logs the board name |
| 2 | `board_display_start/lock/unlock/brightness_set` | home screen shows, touch works |
| 3 | `board_buttons_start` | talk key starts listening, back key goes home |
| 4 | `board_audio_*` | chirp plays, recording is transcribed, replies are spoken |
| 5 | `board_power_read_battery`, `board_power_off` | battery icon, Settings → Power off |
| 6 | `board_camera_*` (only with a camera) | live picture on the camera screen, a photo gets an answer |

The Waveshare C6 board (`boards/waveshare_c6_amoled_216/board/`) is a complete
example: QSPI AMOLED with a small LVGL port, I²C touch, ES8311/ES7210 through
`esp_codec_dev`, a PMIC by registers, and `espressif/button` keys.
The M5Stack CoreS3 Lite (`boards/m5stack_cores3_lite/board/`) is the example for
a board with PSRAM, a camera and reset lines on an IO expander.

Rules:
- The display driver owns LVGL: it calls `lv_init()`, creates the
  `lv_display_t` and runs `lv_timer_handler()` in its own task under the lock.
- Audio is mono 16-bit. The board hides TDM slots, amplifier pins and codec chips.
- Return `ESP_ERR_NOT_SUPPORTED` for hardware that does not exist and set the
  matching `has_*` flag in `board_info_t` to `false`.

## 4. Memory profile (`board_info_t`)

| Field | With PSRAM | Without PSRAM |
| --- | --- | --- |
| `audio_max_record_ms` | 20000 | 8000 with `audio_compress = true` (64 KB) |
| `history_turns_max` | 16 | ~4 |

Large app buffers use `app_malloc_large()` (`app_mem.h`), which takes PSRAM
when it exists and internal RAM otherwise.

Without PSRAM, keep code out of IRAM: on chips like the ESP32-C6, IRAM and the
heap share the same SRAM. Set `CONFIG_LV_ATTRIBUTE_FAST_MEM_USE_IRAM=n` (LVGL
alone moves ~110 KB into IRAM otherwise) and
`CONFIG_FREERTOS_PLACE_FUNCTIONS_INTO_FLASH=y`. Check with
`riscv32-esp-elf-size -A .pio/build/<env>/firmware.elf | grep iram0.text`.

## 5. UI target

Add a `<target name="my_board">` (same name as the board folder) with its
display size to `ui/budgie_ui/project.xml`. If the board needs its own sizes,
add `<styles if_target="my_board">` blocks to the screens: they are applied
after the plain `<styles>` block and override only what they set. Give every
per-target const in `globals.xml` (like `camera_hidden`) a value for the new
target in its own `<consts if_target="my_board">` block. To reuse another board's UI
target instead, add `-DBUDGIE_UI_TARGET=<target>` to `board_build.cmake_extra_args`.

## 6. Build

```sh
pio run -e my_board -t upload -t monitor
```

After you change `sdkconfig.board` or `sdkconfig.defaults`, delete
`sdkconfig.my_board` (or run `pio run -e my_board -t fullclean`). Defaults only
fill values that are not already in the generated sdkconfig.
