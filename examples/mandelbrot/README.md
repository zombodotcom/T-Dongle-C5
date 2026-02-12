# Mandelbrot Set

Cycles through 5 zones: full set → seahorse valley → elephants → spiral → deep zoom. For each zone: 16-frame zoom in, 16-frame zoom out. Full 160×80 resolution, 64 iterations. Escape-time coloring: blue→cyan→green→yellow→red→magenta. Uses `0x0001` (near-black) for in-set pixels to avoid APA102 flicker.

**Source:** `src/mandelbrot/main.cpp`  
**Env:** `mandelbrot`

Pick the env from the PlatformIO status bar → Build → Upload. 160 frames per full cycle. (-O3 -ffast-math)
