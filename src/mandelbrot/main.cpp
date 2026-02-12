/*
 * Mandelbrot Set — T-Dongle-C5
 * Cycles through zones: zoom in, zoom out, move to next. Uses 0x0001
 * (near-black) for in-set pixels to avoid APA102 flicker (see README).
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
static constexpr int MAX_ITER = 64;

// Escape-time colors (blue→cyan→green→yellow→red→magenta). 0x0001 = in-set.
static const uint16_t PALETTE[] = {
  0x0001, 0x001F, 0x07FF, 0x07E0, 0xFFE0, 0xF800, 0xF81F
};
#define N_COLORS 6  // exclude in-set

static uint16_t fb[W * H];

// Zones: { centerRe, centerIm, halfW_wide, halfW_narrow }
// zoom in: wide→narrow, zoom out: narrow→wide, then next zone
static const struct { float cr, ci, halfW_wide, halfW_narrow; } ZONES[] = {
  {-0.75f,  0.0f,    1.75f,  0.12f},   // 0: full set → seahorse
  {-0.745f, 0.113f,  0.2f,   0.006f}, // 1: seahorse valley
  {-0.16f,  1.0405f, 0.25f,  0.012f}, // 2: elephants
  {-0.12f,  0.85f,   0.2f,   0.008f}, // 3: spiral
  {-0.74543f, 0.11301f, 0.03f, 0.002f}, // 4: deep zoom
};
#define N_ZONES 5

static constexpr int FRAMES_PER_PHASE = 16;  // zoom in or zoom out
static constexpr int FRAMES_PER_ZONE = FRAMES_PER_PHASE * 2;
static constexpr int FRAMES_TOTAL = N_ZONES * FRAMES_PER_ZONE;

static int frameIdx = 0;

static uint16_t iterToColor(int iter) {
  if (iter >= MAX_ITER) return 0x0001;  // in-set
  int idx = (iter * N_COLORS) / MAX_ITER;
  if (idx >= N_COLORS) idx = N_COLORS - 1;
  return PALETTE[idx + 1];
}

static inline int mandelbrot(float cr, float ci) {
  float zr = 0, zi = 0;
  for (int i = 0; i < MAX_ITER; i++) {
    float zr2 = zr * zr, zi2 = zi * zi;
    if (zr2 + zi2 > 4.0f) return i;
    zi = 2.0f * zr * zi + ci;
    zr = zr2 - zi2 + cr;
  }
  return MAX_ITER;
}

static void render() {
  const int zoneIdx = frameIdx / FRAMES_PER_ZONE;
  const int phaseIdx = frameIdx % FRAMES_PER_ZONE;
  const int zoomIn = phaseIdx < FRAMES_PER_PHASE;
  const float t = (zoomIn ? phaseIdx : (phaseIdx - FRAMES_PER_PHASE))
    / (float)(FRAMES_PER_PHASE - 1);

  const float cr = ZONES[zoneIdx].cr, ci = ZONES[zoneIdx].ci;
  const float wide = ZONES[zoneIdx].halfW_wide, narrow = ZONES[zoneIdx].halfW_narrow;
  float halfW = zoomIn
    ? wide * (float)pow((double)(narrow / wide), t)
    : narrow * (float)pow((double)(wide / narrow), t);

  const float halfH = halfW * (float)H / (float)W;  // preserve aspect
  const float reMin = cr - halfW, reMax = cr + halfW;
  const float imMin = ci - halfH, imMax = ci + halfH;
  const float scaleRe = (reMax - reMin) / W;
  const float scaleIm = (imMax - imMin) / H;

  for (int py = 0; py < H; py++) {
    float ciy = imMin + (py + 0.5f) * scaleIm;
    for (int px = 0; px < W; px++) {
      float crx = reMin + (px + 0.5f) * scaleRe;
      fb[py * W + px] = iterToColor(mandelbrot(crx, ciy));
    }
  }

  gfx->draw16bitRGBBitmap(0, 0, fb, W, H);
  setLed(0, 0, 0);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);
  delay(20);

  if (!gfx->begin(40000000)) {
    Serial.println("gfx->begin() failed");
    return;
  }
  digitalWrite(TFT_BL, LOW);
  gfx->setRotation(3);

  SPI.begin(6, 7, 2, -1);
  setLed(0, 0, 0);

  Serial.println("Mandelbrot: full 160x80, 64 iter, 16 frames/phase");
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
