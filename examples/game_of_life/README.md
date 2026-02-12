# Game of Life

Conway's Game of Life on the T-Dongle-C5 display.

**T-Dongle-C5 specifics:** Back LED shares MOSI/SCK with the display, so it's driven via `SPI.transfer()` after each draw to keep it off. Uses `0x0001` (near-black) for dead cells instead of `0x0000` — `draw16bitRGBBitmap` sends varied pixels, and pure black forms the APA102 start frame, causing LED flicker. See main README → Back LED.

**Features:**
- 160×80 toroidal grid (1px cells) — edges wrap
- Dense random seed (~38%) + gliders, blinkers, toads
- Age-based colors: green (newborn) → cyan → yellow → magenta
- Scrolling view so the toroidal wrap is visible
- Framebuffer rendering — draws to RAM, then pushes with `draw16bitRGBBitmap` in one go (no flicker)

**Source:** `src/game_of_life/main.cpp`  
**Env:** `game_of_life`

Pick the env from the PlatformIO status bar → Build → Upload.
