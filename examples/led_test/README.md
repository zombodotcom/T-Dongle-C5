# LED Test

Standalone LED demo — **no display**. APA102 DI=2 CI=6 cycles through R, G, B, Yellow, Cyan, Magenta, Off (~500ms each).

**T-Dongle-C5 specifics:** When the display is not used, the LED pins are free. Adafruit DotStar bit-banging works here. When the display is in use, you must drive the LED via `SPI.transfer()` instead — see `led_display_cycle`.

**Source:** `src/led_test/main.cpp`  
**Env:** `led_test`
