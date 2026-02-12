# Examples

Each example is a **folder under `src/`** with its own `main.cpp`:

| Example           | Path                      | Env               |
|-------------------|---------------------------|-------------------|
| Hello Display     | `src/hello_display/`      | hello_display     |
| Game of Life      | `src/game_of_life/`       | game_of_life      |
| Mandelbrot        | `src/mandelbrot/`         | mandelbrot        |
| LED + Display     | `src/led_display_cycle/`  | led_display_cycle |
| LED only          | `src/led_test/`           | led_test          |

**Adding a new example (scales to 20+):**

1. Create `src/<example_name>/main.cpp`
2. In `platformio.ini`, add one env block:

```ini
[env:<example_name>]
extends = env:t-dongle-c5
build_src_filter = "-<*>" "+<example_name/**>"
```

No exclusions. No changes to other envs. Pick the env from the dropdown → Build/Upload.

**Shared pins tip:** When using `draw16bitRGBBitmap` with the back LED off, use `0x0001` for black instead of `0x0000` to avoid APA102 flicker. See main README → Back LED.
