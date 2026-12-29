# Budgie AI

![Budgie AI on a desk, showing its home screen](elements/Budgie_AI.jpeg)

A voice and text chat assistant for ESP32 boards. It uses an
OpenAI-compatible API. **Only tested with the Groq API.**

## Tested models

Tested with [Groq](https://console.groq.com). On the setup page, choose
**Groq** as the provider, then enter:

| Setting | Value |
| --- | --- |
| Base URL | `https://api.groq.com/openai/v1` |
| Model | `openai/gpt-oss-20b` |
| Vision model (camera) | `qwen/qwen3.8-27b` |
| Speech-to-text | `whisper-large-v3-turbo` |
| Text-to-speech | `canopylabs/orpheus-v1-english` |
| Voice | `hannah` (female) |
| Max reply tokens | `1000` |

## Supported boards

🛍️ = affiliate link

| Board | Env name | Screen |
| --- | --- | --- |
| [🛍️ Waveshare ESP32-C6-Touch-AMOLED-2.16 ](https://www.waveshare.com/esp32-c6-touch-amoled-2.16.htm?&aff_id=104576) | `waveshare_c6_amoled_216` | 480×480 touch |
| M5Stack CoreS3 Lite | `m5stack_cores3_lite` | 320×240 touch, camera |

To add another board, see [docs/ADDING_A_BOARD.md](docs/ADDING_A_BOARD.md).

## Build and flash

```sh
pio run                # build the default board (Waveshare)
pio run -e m5stack_cores3_lite   # build another board by its env name
pio run -t upload      # flash over USB-C
pio device monitor     # logs
```

The first build takes several minutes because it downloads ESP-IDF.

After flashing, set up Wi-Fi and your API key from the web page. Once the board
is on your network, the page is at **http://budgie.local**.

## Controls

Click your board to show its controls.

<details>
<summary><b>Waveshare ESP32-C6-Touch-AMOLED-2.16</b></summary>

| Input | Action |
| --- | --- |
| Mic button on screen | Tap to listen, tap to stop, tap again to send |
| **BOOT** | Hold to talk, release to send |
| **PWR** short press | Wake the screen, stop, go home |
| **PWR** hold 4 s | Power off |
| **PWR** while off | Power on |

Voice recordings are up to 8 seconds. If flashing fails, hold **BOOT** while
plugging in USB.

</details>

<details>
<summary><b>M5Stack CoreS3 Lite</b></summary>

| Input | Action |
| --- | --- |
| Mic button on screen | Tap to listen, tap to stop, tap again to send |
| Camera button on screen | Take a photo and ask about it |
| **PWR** short press | Wake the screen, stop, go home |
| **PWR** hold 4 s | Power off |
| **PWR** while off | Power on |
| **RST** | Restart the board |

This board has no talk key, so use the mic button on the screen. Voice
recordings are up to 20 seconds. If flashing fails, hold **RST** for about
3 seconds until the green light turns on, then flash again.

</details>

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
