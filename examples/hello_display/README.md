# Hello Display

Color test (red → green → blue → black) then **"hello Kayla"** centered in green on the ST7735.

**T-Dongle-C5 specifics:** Back LED shares MOSI/SCK with the display. Uses `SPI.transfer()` to keep the LED off. For `fillScreen` this is straightforward; if you switch to `draw16bitRGBBitmap`, use `0x0001` for black to avoid APA102 flicker (see main README).

**Source:** `src/hello_display/main.cpp`  
**Env:** `hello_display`

Pick the env from the PlatformIO status bar → Build → Upload.
