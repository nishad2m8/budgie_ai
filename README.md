# Budgie AI

![Budgie AI on a desk, showing its home screen](elements/Budgie_AI.jpeg)

A voice and text chat assistant for ESP32 boards. It uses an
OpenAI-compatible API. **Only tested with the Groq API.**

## Supported boards

🛍️ = affiliate link

| Board | Env name | Screen |
| --- | --- | --- |
| [🛍️ Waveshare ESP32-C6-Touch-AMOLED-2.16 ](https://www.waveshare.com/esp32-c6-touch-amoled-2.16.htm?&aff_id=104576) | `waveshare_c6_amoled_216` | 480 × 480 touch |

To add another board, see [docs/ADDING_A_BOARD.md](docs/ADDING_A_BOARD.md).

## Build and flash

```sh
pio run                # build
pio run -t upload      # flash over USB-C
pio device monitor     # logs
```

The first build takes several minutes because it downloads ESP-IDF.

After flashing, set up Wi-Fi and your API key from the web page. Once the board
is on your network, the page is at **http://budgie.local**.

## Controls

| Input | Action |
| --- | --- |
| Mic button on screen | Tap to listen, tap again to send |
| **BOOT** | Hold to talk, release to send |
| **PWR** short press | Wake the screen, stop, go home |
| **PWR** hold 4 s | Power off |
| **PWR** while off | Power on |

Voice recordings are up to 8 seconds. If flashing fails, hold **BOOT** while
plugging in USB.

## Edit the UI

**View it online:** [Open in LVGL Online Viewer](https://viewer.lvgl.io/?repo=https://github.com/nishad2m8/budgie_ai/tree/main/ui/budgie_ui).
Sign in with GitHub to preview the UI and try XML changes in the browser. The
viewer can't save changes or compile C code.

**Edit it locally:**

1. Open `ui/budgie_ui` in the LVGL Pro Editor.
2. Select your board's target in the preview.
3. Edit the XML, then export with **Ctrl+B**.
4. Run `pio run -t upload`.

Don't edit `*_gen.c` or `*_gen.h` files: each export overwrites them.

## Folders

| Path | What it is |
| --- | --- |
| `src/` | App logic |
| `components/` | Services: AI, audio, Wi-Fi, web setup, settings |
| `boards/` | One folder per board: drivers, pins, partitions |
| `ui/budgie_ui/` | The UI (LVGL Pro project) |

## Support

If you like this project, you can support it here:

[☕ Buy Me a Coffee](https://buymeacoffee.com/nishad2m8)
