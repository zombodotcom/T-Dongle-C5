/*
 * Mandelbrot Set — T-Dongle-C5  (ESP32-C5 optimized)
 * Single-core RISC-V, no FPU → Q4.28 fixed-point math throughout.
 *
 * Optimizations:
 *   1. Q4.28 fixed-point inner loop (no software float penalty)
 *   2. Cardioid & period-2 bulb skip (~30% of pixels in wide views)
 *   3. Brent's periodicity detection (doubling period, exact fixed-point compare)
 *   4. Precomputed zoom table (eliminates per-frame pow() calls)
 *   5. Precomputed color LUT (one lookup per pixel, no division)
 *   6. Single-core only (no dual-core overhead)
 *
 * 10 zones chosen for MAX_ITER=48 on 160×80:
 *   - All targets sit on the fractal BOUNDARY (spirals, tendrils, cusps)
 *   - halfW_narrow >= ~0.015 — avoids large black regions at low iter count
 *   - Wide zoom shows recognizable structure before zooming in
 *
 * Uses 0x0001 (near-black) for in-set pixels to avoid APA102 flicker.
 */

#include <Arduino.h>
#include <math.h>
#include <SPI.h>
#include <Arduino_GFX_Library.h>

static constexpr int TFT_CS   = 10;
static constexpr int TFT_SCK  = 6;
static constexpr int TFT_MOSI = 2;
static constexpr int TFT_MISO = 7;
static constexpr int TFT_DC   = 3;
static constexpr int TFT_RST  = 1;
static constexpr int TFT_BL   = 0;

Arduino_DataBus *bus = new Arduino_ESP32SPI(
  TFT_DC, TFT_CS, TFT_SCK, TFT_MOSI, TFT_MISO, FSPI, true);
Arduino_GFX *gfx = new Arduino_ST7735(
  bus, TFT_RST, 0, true, 80, 160, 26, 1, 26, 1, true);

static void setLed(uint8_t r, uint8_t g, uint8_t b) {
  SPI.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
  SPI.transfer(0x00); SPI.transfer(0x00); SPI.transfer(0x00); SPI.transfer(0x00);
  SPI.transfer(0xFF); SPI.transfer(b); SPI.transfer(g); SPI.transfer(r);
  SPI.transfer(0xFF); SPI.transfer(0xFF); SPI.transfer(0xFF); SPI.transfer(0xFF);
  SPI.endTransaction();
}

static constexpr int W = 160;
static constexpr int H = 80;
static constexpr int MAX_ITER = 48;

// Q4.28 fixed-point: range ±8.0, resolution ~3.7e-9
typedef int32_t fixed_t;
typedef int64_t fixed64_t;

#define FRAC_BITS   28
#define FIXED_ONE   (1 << FRAC_BITS)
#define F2FIX(f)    ((fixed_t)((f) * (double)FIXED_ONE))
#define FMUL(a, b)  ((fixed_t)(((fixed64_t)(a) * (fixed64_t)(b)) >> FRAC_BITS))

static constexpr fixed_t ESCAPE_R2 = F2FIX(4.0);

// blue → cyan → green → yellow → red → magenta.  0x0001 = in-set.
static const uint16_t PALETTE[] = {
  0x0001, 0x001F, 0x07FF, 0x07E0, 0xFFE0, 0xF800, 0xF81F
};
#define N_COLORS 6

static uint16_t colorLUT[MAX_ITER + 1];
static uint16_t fb[W * H];

static void buildColorLUT() {
  for (int i = 0; i < MAX_ITER; i++) {
    int idx = (i * N_COLORS) / MAX_ITER;
    if (idx >= N_COLORS) idx = N_COLORS - 1;
    colorLUT[i] = PALETTE[idx + 1];
  }
  colorLUT[MAX_ITER] = 0x0001;
}

/*
 * Zones: { centerRe, centerIm, halfW_wide, halfW_narrow }
 * halfW_narrow >= 0.04 — deeper zooms need 200+ iters to show detail, at 48 iters = black
 */
static const struct { float cr, ci, halfW_wide, halfW_narrow; } ZONES[] = {
  {-0.55f,    0.0f,     1.8f,   0.4f   },  // 0: full set → seahorse approach
  {-0.745f,   0.113f,   0.3f,   0.06f  },  // 1: seahorse valley spirals
  {-0.7435f,  0.1314f,  0.15f,  0.04f  },  // 2: seahorse tail (Misiurewicz)
  { 0.275f,   0.007f,   0.3f,   0.055f },  // 3: elephant valley (right cusp)
  { 0.285f,   0.014f,   0.08f,  0.04f  },  // 4: elephant trunk detail
  {-0.7615f,  0.0848f,  0.15f,  0.04f  },  // 5: double spiral (west seahorse)
  {-0.170337f, -1.06506f, 0.3f, 0.055f },  // 6: lightning tendrils (below set)
  {-1.256f,   0.02f,    0.12f,  0.04f  },  // 7: scepter valley (period-2/4)
  {-0.12f,    0.75f,    0.2f,   0.05f  },  // 8: period-3 bulb spirals
  {-0.235f,   0.827f,   0.12f,  0.04f  },  // 9: mini-Mandelbrot island
};
#define N_ZONES 10

static constexpr int FRAMES_PER_PHASE = 12;
static constexpr int FRAME_DELAY_MS   = 80;
static constexpr int FRAMES_PER_ZONE  = FRAMES_PER_PHASE * 2;
static constexpr int FRAMES_TOTAL     = N_ZONES * FRAMES_PER_ZONE;

static int frameIdx = 0;

static float zoomTable[N_ZONES][FRAMES_PER_ZONE];

static void buildZoomTable() {
  for (int z = 0; z < N_ZONES; z++) {
    float wide   = ZONES[z].halfW_wide;
    float narrow = ZONES[z].halfW_narrow;
    float ratio_in  = narrow / wide;
    float ratio_out = wide / narrow;
    for (int i = 0; i < FRAMES_PER_PHASE; i++) {
      float t = (FRAMES_PER_PHASE > 1)
        ? (float)i / (float)(FRAMES_PER_PHASE - 1) : 0.0f;
      zoomTable[z][i] = wide * (float)pow((double)ratio_in, t);
      zoomTable[z][FRAMES_PER_PHASE + i] = narrow * (float)pow((double)ratio_out, t);
    }
  }
}

static inline int mandelbrot_fixed(fixed_t cr, fixed_t ci) {
  fixed_t cr_q = cr - F2FIX(0.25);
  fixed_t ci2  = FMUL(ci, ci);
  fixed_t q    = FMUL(cr_q, cr_q) + ci2;
  if (FMUL(q, q + cr_q) <= (ci2 >> 2))
    return MAX_ITER;

  fixed_t cr1 = cr + FIXED_ONE;
  if (FMUL(cr1, cr1) + ci2 <= F2FIX(0.0625))
    return MAX_ITER;

  fixed_t zr = 0, zi = 0;
  fixed_t saved_zr = 0, saved_zi = 0;
  int check_period  = 8;
  int check_counter = 0;

  for (int i = 0; i < MAX_ITER; i++) {
    fixed_t zr2 = FMUL(zr, zr);
    fixed_t zi2 = FMUL(zi, zi);
    if (zr2 + zi2 > ESCAPE_R2) return i;

    zi = (FMUL(zr, zi) << 1) + ci;
    zr = zr2 - zi2 + cr;

    if (zr == saved_zr && zi == saved_zi)
      return MAX_ITER;

    if (++check_counter >= check_period) {
      saved_zr = zr;
      saved_zi = zi;
      check_counter = 0;
      check_period <<= 1;
      if (check_period > MAX_ITER) check_period = MAX_ITER;
    }
  }
  return MAX_ITER;
}

static void render() {
  const int zoneIdx  = frameIdx / FRAMES_PER_ZONE;
  const int phaseIdx = frameIdx % FRAMES_PER_ZONE;

  float halfW = zoomTable[zoneIdx][phaseIdx];
  float halfH = halfW * (float)H / (float)W;

  float cr_center = ZONES[zoneIdx].cr;
  float ci_center = ZONES[zoneIdx].ci;

  fixed_t reMin   = F2FIX(cr_center - halfW);
  fixed_t imMin   = F2FIX(ci_center - halfH);
  fixed_t scaleRe = F2FIX((2.0f * halfW) / W);
  fixed_t scaleIm = F2FIX((2.0f * halfH) / H);

  fixed_t baseRe = reMin + (scaleRe >> 1);
  fixed_t baseIm = imMin + (scaleIm >> 1);

  uint16_t *px_ptr = fb;
  for (int py = 0; py < H; py++) {
    fixed_t ci = baseIm + (fixed_t)((fixed64_t)scaleIm * py);
    for (int px = 0; px < W; px++) {
      fixed_t cr = baseRe + (fixed_t)((fixed64_t)scaleRe * px);
      *px_ptr++ = colorLUT[mandelbrot_fixed(cr, ci)];
    }
  }

  gfx->draw16bitRGBBitmap(0, 0, fb, W, H);
  setLed(0, 0, 0);
  if (FRAME_DELAY_MS > 0) delay(FRAME_DELAY_MS);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);
  delay(20);

  if (!gfx->begin(62000000)) {
    Serial.println("gfx->begin() failed");
    return;
  }
  digitalWrite(TFT_BL, LOW);
  gfx->setRotation(3);

  SPI.begin(6, 7, 2, -1);
  setLed(0, 0, 0);

  buildColorLUT();
  buildZoomTable();

  Serial.println("Mandelbrot: C5 fixed-point, 10 zones, 48 iter");
  unsigned long t0 = millis();
  render();
  Serial.printf("Frame 0 in %lu ms\n", millis() - t0);
}

void loop() {
  frameIdx = (frameIdx + 1) % FRAMES_TOTAL;
  unsigned long t0 = millis();
  render();
  int z = frameIdx / FRAMES_PER_ZONE;
  int p = frameIdx % FRAMES_PER_ZONE;
  Serial.printf("Frame %d (zone %d/%d, %s) in %lu ms\n",
    frameIdx, z, N_ZONES, p < FRAMES_PER_PHASE ? "zoom in" : "zoom out",
    millis() - t0);
}
