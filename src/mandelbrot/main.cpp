/*
 * Mandelbrot Set — T-Dongle-C5
 * Optimized for ESP32-C5 (RISC-V, no FPU): fixed-point math, cardioid/bulb skip,
 * periodicity check, precomputed zoom table. Single-core.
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

// Q4.28 fixed-point (no FPU on C5)
typedef int32_t fixed_t;
#define FRAC_BITS 28
#define FLOAT_TO_FIXED(f) ((fixed_t)((f) * (1 << FRAC_BITS)))
#define FIXED_MUL(a, b)   ((fixed_t)(((int64_t)(a) * (b)) >> FRAC_BITS))

// Escape-time colors (blue→cyan→green→yellow→red→magenta). 0x0001 = in-set.
static const uint16_t PALETTE[] = {
  0x0001, 0x001F, 0x07FF, 0x07E0, 0xFFE0, 0xF800, 0xF81F
};
#define N_COLORS 6

static uint16_t fb[W * H];
static uint16_t colorLUT[MAX_ITER + 1];  // precomputed: iter -> color (no branch/div per pixel)

// Zones: { centerRe, centerIm, halfW_wide, halfW_narrow }
// Deeper zooms — narrow values reduced ~2×
static const struct { float cr, ci, halfW_wide, halfW_narrow; } ZONES[] = {
  {-0.745f,  0.113f,  1.5f,   0.08f},   // 0: full set → seahorse valley
  {-0.745f,  0.113f,  0.2f,   0.015f},  // 1: seahorse valley detail
  {-0.5f,    0.5f,    0.5f,   0.04f},   // 2: valley of spirals
  {-0.16f,   1.0405f, 0.3f,   0.02f},   // 3: elephants
  {-0.12f,   0.85f,   0.25f,  0.015f},  // 4: spiral filaments
  {-0.727f,  0.19f,   0.12f,  0.01f},   // 5: antenna tendrils
  {-0.235f,  0.827f,  0.12f,  0.012f},  // 6: mini mandelbrot
};
#define N_ZONES 7

static constexpr int FRAMES_PER_PHASE = 12;  // more frames = slower zoom
static constexpr int FRAME_DELAY_MS = 80;    // pause per frame so you can see it
static constexpr int FRAMES_PER_ZONE = FRAMES_PER_PHASE * 2;
static constexpr int FRAMES_TOTAL = N_ZONES * FRAMES_PER_ZONE;

static int frameIdx = 0;

// Precomputed zoom factors (no pow() in render)
static float zoomTable[N_ZONES][FRAMES_PER_ZONE];

// Cardioid and period-2 bulb check — skip ~30% of pixels in full-set view
// ci²/4 = ci_sq >> 2 (free shift vs multiply)
static inline bool inCardioidOrBulb(fixed_t cr, fixed_t ci) {
  const fixed_t quarter = FLOAT_TO_FIXED(0.25f);
  const fixed_t cr_minus_q = cr - quarter;
  const fixed_t ci_sq = FIXED_MUL(ci, ci);
  const fixed_t q_sq = FIXED_MUL(cr_minus_q, cr_minus_q) + ci_sq;
  if (FIXED_MUL(q_sq, q_sq + cr_minus_q) <= (ci_sq >> 2))
    return true;
  const fixed_t cr_plus_1 = cr + FLOAT_TO_FIXED(1.0f);
  const fixed_t dist_sq = FIXED_MUL(cr_plus_1, cr_plus_1) + ci_sq;
  return dist_sq <= FLOAT_TO_FIXED(0.0625f);
}

// Brent's periodicity detection — doubles check period (8→16→32→...) to catch longer cycles
static inline int mandelbrot_fixed(fixed_t cr, fixed_t ci) {
  if (inCardioidOrBulb(cr, ci)) return MAX_ITER;

  fixed_t zr = 0, zi = 0;
  const fixed_t escape = FLOAT_TO_FIXED(4.0f);
  fixed_t saved_zr = 0, saved_zi = 0;
  int next_check = 8, step = 8;

  for (int i = 0; i < MAX_ITER; i++) {
    fixed_t zr2 = FIXED_MUL(zr, zr);
    fixed_t zi2 = FIXED_MUL(zi, zi);
    if (zr2 + zi2 > escape) return i;

    if (i == next_check) {
      if (zr == saved_zr && zi == saved_zi) return MAX_ITER;
      saved_zr = zr;
      saved_zi = zi;
      next_check += step;
      step <<= 1;
    }

    zi = (FIXED_MUL(zr, zi) << 1) + ci;
    zr = zr2 - zi2 + cr;
  }
  return MAX_ITER;
}

static void render() {
  const int zoneIdx = frameIdx / FRAMES_PER_ZONE;
  const int phaseIdx = frameIdx % FRAMES_PER_ZONE;
  const float halfW = zoomTable[zoneIdx][phaseIdx];
  const float halfH = halfW * (float)H / (float)W;

  const float reMin = ZONES[zoneIdx].cr - halfW;
  const float imMin = ZONES[zoneIdx].ci - halfH;
  const float scaleRe = (2.0f * halfW) / W;
  const float scaleIm = (2.0f * halfH) / H;

  const fixed_t reMin_f = FLOAT_TO_FIXED(reMin);
  const fixed_t imMin_f = FLOAT_TO_FIXED(imMin);
  const fixed_t scaleRe_f = FLOAT_TO_FIXED(scaleRe);
  const fixed_t scaleIm_f = FLOAT_TO_FIXED(scaleIm);
  const fixed_t baseRe = reMin_f + (scaleRe_f >> 1);  // +0.5 pixel
  const fixed_t baseIm = imMin_f + (scaleIm_f >> 1);

  for (int py = 0; py < H; py++) {
    fixed_t ciy = baseIm + (fixed_t)((int64_t)scaleIm_f * py);
    for (int px = 0; px < W; px++) {
      fixed_t crx = baseRe + (fixed_t)((int64_t)scaleRe_f * px);
      fb[py * W + px] = colorLUT[mandelbrot_fixed(crx, ciy)];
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

  // Precompute color LUT (single array index, no branch/div per pixel)
  for (int i = 0; i <= MAX_ITER; i++) {
    if (i >= MAX_ITER) colorLUT[i] = 0x0001;
    else {
      int idx = (i * N_COLORS) / MAX_ITER;
      if (idx >= N_COLORS) idx = N_COLORS - 1;
      colorLUT[i] = PALETTE[idx + 1];
    }
  }

  // Precompute zoom table (no pow() in render)
  for (int z = 0; z < N_ZONES; z++) {
    const float wide = ZONES[z].halfW_wide, narrow = ZONES[z].halfW_narrow;
    for (int i = 0; i < FRAMES_PER_PHASE; i++) {
      float t = (FRAMES_PER_PHASE > 1) ? (float)i / (FRAMES_PER_PHASE - 1) : 0.0f;
      zoomTable[z][i] = wide * (float)pow((double)(narrow / wide), t);
    }
    for (int i = 0; i < FRAMES_PER_PHASE; i++) {
      float t = (FRAMES_PER_PHASE > 1) ? (float)i / (FRAMES_PER_PHASE - 1) : 0.0f;
      zoomTable[z][FRAMES_PER_PHASE + i] = narrow * (float)pow((double)(wide / narrow), t);
    }
  }

  Serial.println("Mandelbrot: fixed-point 160x80, 48 iter, C5 optim");
  unsigned long t0 = millis();
  render();
  Serial.printf("Frame 0 in %lu ms\n", millis() - t0);
}

void loop() {
  frameIdx = (frameIdx + 1) % FRAMES_TOTAL;
  unsigned long t0 = millis();
  render();
  int z = frameIdx / FRAMES_PER_ZONE, p = frameIdx % FRAMES_PER_ZONE;
  Serial.printf("Frame %d (zone %d, %s) in %lu ms\n",
    frameIdx, z, p < FRAMES_PER_PHASE ? "zoom in" : "zoom out", millis() - t0);
}
