# led_test

Standalone LED test — **no display**. Use this to figure out the back LED pins and protocol on T-Dongle-C5.

Cycles every ~4s through:
1. **APA102 DI=2 CI=7** — 2s blue, 2s off
2. **APA102 DI=2 CI=6** — 2s blue, 2s off  
3. **WS2812 DI=2** — 2s blue, 2s off

Open Serial at 115200. When the LED shows **steady blue then off** (no flickering), that config works. Report which one and we'll fix game_of_life.
