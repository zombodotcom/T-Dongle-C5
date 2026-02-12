# Game of Life

Conway's Game of Life on the T-Dongle-C5 display. Back LED kept off via SPI (shared pins with display). Uses `0x0001` (near-black) for dead cells instead of `0x0000` to avoid APA102 flicker when using `draw16bitRGBBitmap` (see main README).

**Features:**
- 160×80 toroidal grid (1px cells) — edges wrap
- Dense random seed (~38%) + gliders, blinkers, toads
- Age-based colors: green (newborn) → cyan → yellow → magenta
- Scrolling view so the toroidal wrap is visible
- Framebuffer rendering — draws to RAM, then pushes in one go (no flicker)

**Source:** `src/game_of_life/main.cpp`  
**Env:** `game_of_life`

Pick the env from the PlatformIO status bar → Build → Upload.
