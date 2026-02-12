# Examples

Each example is a **folder with its own `main.cpp`**. You choose which one to build by **selecting the env** in the PlatformIO status bar (bottom left).

- **hello_display** → builds `examples/hello_display`
- **t-dongle-c5** → builds root `src/`

To add another example: create `examples/your_example/main.cpp`, then in `platformio.ini` add:

```ini
[env:your_example]
extends = env:t-dongle-c5
src_dir = examples/your_example
```

It will appear in the env dropdown automatically.

## hello_display

- **Path:** `hello_display/main.cpp`
- **What it does:** Brings up the 0.96" ST7735 with correct offsets and rotation, runs a short red → green → blue → black color test, then draws **"hello Kayla"** centered in green on black.

To change the text or colors, edit `hello_display/main.cpp`.
