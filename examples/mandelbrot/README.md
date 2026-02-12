# Mandelbrot Set

Cycles through 7 zones: full set → seahorse valley → valley of spirals → elephants → spiral filaments → antenna tendrils → mini mandelbrot. For each zone: 12-frame zoom in, 12-frame zoom out. 80 ms delay per frame so you can see the zoom. Full 160×80 resolution, 48 iterations.

**ESP32-C5 optimizations** (RISC-V, no FPU): Q4.28 fixed-point math (~3–5× faster than float), cardioid/bulb skip (~30% of pixels in full-set view), periodicity check for early bailout in black interior, precomputed zoom table (no `pow()` in render). C5 is single-core, so no multi-core splitting. See main README → ESP32-C5 hardware notes.

Escape-time coloring: blue→cyan→green→yellow→red→magenta. Uses `0x0001` (near-black) for in-set pixels to avoid APA102 flicker (display and LED share pins).

**Source:** `src/mandelbrot/main.cpp`  
**Env:** `mandelbrot`

Pick the env from the PlatformIO status bar → Build → Upload. 168 frames per full cycle (~14 s with delay). (-O3 -ffast-math -funroll-loops)
