# T-Dongle-C5

Community examples and PlatformIO setup for the **LILYGO T-Dongle-C5** (ESP32-C5 + 0.96" ST7735 80×160 LCD) until LilyGO publish official support.

- **Board:** [LILYGO T-Dongle-C5](https://lilygo.cc/products/t-dongle-c5) — ESP32-C5, 16MB Flash, 8MB PSRAM, 0.96" IPS ST7735
- **Display driver:** [Arduino_GFX](https://github.com/moononournation/Arduino_GFX) by moononournation (used here via GitHub, not the PIO registry)
- **Platform:** [pioarduino/platform-espressif32](https://github.com/pioarduino/platform-espressif32) for ESP32-C5 in Arduino

## Quick start

1. Clone this repo (or use your `t-dongle-c5` folder).
2. Open the project in VS Code with PlatformIO.
3. Build and upload (default env `t-dongle-c5` builds the `hello_display` example).
4. Plug the dongle over USB; you should see a short color test then **"hello Kayla"** centered on the screen.

## Project layout

- **`examples/hello_display/`** — Working “hello” demo: color test + centered text on the ST7735.
- **`src/`** — Alternative main source; used only if you point `src_dir` back to `src` in `platformio.ini`.
- **`platformio.ini`** — Default: `src_dir = examples/hello_display` so the example is what gets built.

## Switching examples

In `platformio.ini`, under `[platformio]`:

- `src_dir = examples/hello_display` — build the hello display example (default).
- Comment that line out to build from `src/` instead.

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
