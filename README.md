# T-Dongle-C5

Community examples and PlatformIO setup for the **LILYGO T-Dongle-C5** (ESP32-C5 + 0.96" ST7735 80×160 LCD) until LilyGO publish official support.

- **Board:** [LILYGO T-Dongle-C5](https://lilygo.cc/products/t-dongle-c5) — ESP32-C5, 16MB Flash, 8MB PSRAM, 0.96" IPS ST7735
- **Display driver:** [Arduino_GFX](https://github.com/moononournation/Arduino_GFX) by moononournation (used here via GitHub, not the PIO registry)
- **Platform:** [pioarduino/platform-espressif32](https://github.com/pioarduino/platform-espressif32) for ESP32-C5 in Arduino

## ESP32-C5 hardware notes

- **Single-core RISC-V** — no second core; avoid dual-core task splitting.
- **No hardware FPU** — float math is software-emulated. For compute-heavy code (e.g. Mandelbrot), **fixed-point math** (Q4.28, Q16.16) gives ~3–5× speedup over float.

## Quick start

1. Clone this repo (or use your `t-dongle-c5` folder).
2. Open the project in VS Code with PlatformIO.
3. Pick env from the status bar (e.g. **hello_display**, **game_of_life**, **mandelbrot**, **led_display_cycle**, **led_test**), then Build and Upload.
4. Plug the dongle over USB.

## Project layout

- **`src/<example_name>/`** — One folder per example, each with `main.cpp`. Each env includes only its folder via `build_src_filter`. Adding example 20 = one new folder + one new env block. No exclusions.

## Switching examples

Pick the env from the PlatformIO status bar dropdown: **hello_display**, **game_of_life**, **mandelbrot**, **led_display_cycle**, **led_test**. Build and Upload compile and flash that example.

## Pinout (from product image)

| Function   | GPIO |
|-----------|------|
| TFT_CS    | 10   |
| TFT_SCK   | 6    |
| TFT_MOSI  | 2    |
| TFT_MISO  | 7    |
| TFT_RS/DC | 3    |
| TFT_RST   | 1    |
| TFT_BL    | 0 (active-LOW) |
| Back LED (APA102) | DI=2, CI=6 (shared with MOSI/SCK) |

## Back LED + display (shared pins)

The back APA102 LED shares **MOSI (2)** and **SCK (6)** with the display SPI. Because the display owns the SPI bus, you must **drive the APA102 via SPI** — not via Adafruit DotStar's bit-banging:

1. **`SPI.begin(6, 7, 2, -1)`** — ESP32-C5 default SPI pins are 8/10; you must explicitly set SCK=6, MOSI=2 so the Arduino SPI uses the same pins as the display.
2. **APA102 over SPI** — Send APA102 frames (start, LED data, end) with `SPI.transfer()`. The display's CS stays high, so only the LED receives the data.

**Example usage:**
- **Display-only** (`hello_display`, `game_of_life`, `mandelbrot`): use `setLed(0,0,0)` after each draw to keep the LED off.
- **Display + LED** (`led_display_cycle`): uses `setLed(r,g,b)` to cycle complementary colors.
- **LED-only** (`led_test`): no display; Adafruit DotStar on pins 2/6 works fine.

**Avoiding LED flicker with `draw16bitRGBBitmap`:**  
`fillScreen` sends one repeated color, so its data rarely forms valid APA102 frames. But `draw16bitRGBBitmap` sends varied pixels — pure black `0x0000` gives `0x00,0x00,0x00,0x00`, which is the APA102 start frame the LED interprets, causing flicker. Use **`0x0001` (near-black)** instead of `0x0000` for backgrounds; it's visually identical but avoids that pattern.

**Why LED-only can use DotStar:** When the display is not used, the APA102 shares pins with nothing, so Adafruit DotStar bit-banging works. When the display drives SPI, you must use `SPI.transfer()` for the LED instead.

## Publishing this repo on GitHub

1. Create a new repo on GitHub (e.g. `T-Dongle-C5` or `t-dongle-c5-examples`).
2. In your local `t-dongle-c5` folder:
   ```bash
   git init
   git add .
   git commit -m "Initial: T-Dongle-C5 PlatformIO + hello_display example"
   git remote add origin https://github.com/zombodotcom/T-Dongle-C5.git
   git branch -M main
   git push -u origin main
   ```
3. Optionally add a description and link to the LILYGO product page in the repo description.

## License

Use and adapt as you like. When LilyGO release an official T-Dongle-C5 repo, consider switching to that for board definitions and more examples.
