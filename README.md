# T-Dongle-C5

Community examples and PlatformIO setup for the **LILYGO T-Dongle-C5** (ESP32-C5 + 0.96" ST7735 80×160 LCD) until LilyGO publish official support.

- **Board:** [LILYGO T-Dongle-C5](https://lilygo.cc/products/t-dongle-c5) — ESP32-C5, 16MB Flash, 8MB PSRAM, 0.96" IPS ST7735
- **Display driver:** [Arduino_GFX](https://github.com/moononournation/Arduino_GFX) by moononournation (used here via GitHub, not the PIO registry)
- **Platform:** [pioarduino/platform-espressif32](https://github.com/pioarduino/platform-espressif32) for ESP32-C5 in Arduino

## Quick start

1. Clone this repo (or use your `t-dongle-c5` folder).
2. Open the project in VS Code with PlatformIO.
3. Pick env from the status bar (**hello_display**, **game_of_life**, or **t-dongle-c5**), then Build and Upload.
4. Plug the dongle over USB.

## Project layout

- **`src/<example_name>/`** — One folder per example, each with `main.cpp`. Each env includes only its folder via `build_src_filter`. Adding example 20 = one new folder + one new env block. No exclusions.

## Switching examples

Pick the env from the PlatformIO status bar dropdown: **hello_display**, **game_of_life**, or **t-dongle-c5**. Build and Upload compile and flash that example.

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
| Back LED (APA102) | DI=2, CI=7 (shared with MOSI/MISO) |

The back APA102 shares pins with display SPI. Examples init it off via `Adafruit_DotStar`.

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
