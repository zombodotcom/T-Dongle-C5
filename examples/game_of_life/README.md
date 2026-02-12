# Game of Life

Conway's Game of Life on the T-Dongle-C5 display.

**Features:**
- 160×80 toroidal grid (1px cells) — edges wrap
- Dense random seed (~38%) + gliders, blinkers, toads
- Age-based colors: green (newborn) → cyan → yellow → magenta
- Scrolling view so the toroidal wrap is visible
- Framebuffer rendering — draws to RAM, then pushes in one go (no flicker)

**Source:** `src/game_of_life/main.cpp`  
**Env:** `game_of_life`

Pick the env from the PlatformIO status bar → Build → Upload.
