# LED + Display Cycle

Display and back LED cycle **different colors** (complementary pairs: red↔cyan, green↔magenta, blue↔yellow, etc.) every 500ms.

**T-Dongle-C5 specifics:** Display and LED share MOSI/SCK. Both must use the same SPI bus — `SPI.begin(6, 7, 2, -1)` and `SPI.transfer()` for the LED. `fillScreen` sends one repeated color, so it rarely forms valid APA102 frames; the LED is updated after each draw.

**Source:** `src/led_display_cycle/main.cpp`  
**Env:** `led_display_cycle`
