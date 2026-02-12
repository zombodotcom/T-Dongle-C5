/*
 * Conway's Game of Life — T-Dongle-C5
 * Toroidal grid, 1px cells. Dense random + gliders/blinkers.
 * Back LED kept off via SPI (shared pins — see README).
 */

#include <Arduino.h>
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

// Grid: 160 cols x 80 rows = 160x80 with 1px cells (lots of stuff)
static constexpr int COLS = 160;
static constexpr int ROWS = 80;
static constexpr int CELL_PX = 1;
static constexpr int W = COLS * CELL_PX;  // 160
static constexpr int H = ROWS * CELL_PX;  // 80

// 0=dead, 1-4=alive with age (for color)
static uint8_t grid[2][COLS][ROWS];
static int cur = 0;
static int scrollX = 0, scrollY = 0;
static uint16_t fb[W * H];  // framebuffer for flicker-free update

static const uint16_t COLORS[] = {0x0000, 0x07E0, 0x07FF, 0xFFE0, 0xF81F};  // _, green, cyan, yellow, magenta

static int countNeighbors(int c, int r) {
  int n = 0;
  for (int dc = -1; dc <= 1; dc++)
    for (int dr = -1; dr <= 1; dr++)
      if (dc != 0 || dr != 0)
        n += (grid[cur][(c + dc + COLS) % COLS][(r + dr + ROWS) % ROWS] != 0) ? 1 : 0;
  return n;
}

static void step() {
  int next = 1 - cur;
  for (int c = 0; c < COLS; c++)
    for (int r = 0; r < ROWS; r++) {
      int n = countNeighbors(c, r);
      uint8_t v = grid[cur][c][r];
      if (v) {
        grid[next][c][r] = (n == 2 || n == 3) ? (v < 4 ? v + 1 : 4) : 0;
      } else {
        grid[next][c][r] = (n == 3) ? 1 : 0;
      }
    }
  cur = next;
}

static void draw() {
  // Use 0x0001 (near-black) instead of 0x0000 for dead cells — avoids APA102 start
  // frame (0x00,0x00,0x00,0x00) that display pixel data would otherwise form,
  // which the LED interprets and causes flicker. fillScreen avoids this by
  // repeating one color; draw16bitRGBBitmap sends varied pixels.
  for (int i = 0; i < W * H; i++) fb[i] = 0x0001;
  for (int c = 0; c < COLS; c++)
    for (int r = 0; r < ROWS; r++) {
      uint8_t v = grid[cur][c][r];
      if (v) {
        int x = (c * CELL_PX + scrollX) % W;
        int y = (r * CELL_PX + scrollY) % H;
        fb[y * W + x] = COLORS[v];
      }
    }
  gfx->draw16bitRGBBitmap(0, 0, fb, W, H);
  scrollX = (scrollX + 1) % W;
  scrollY = (scrollY + 1) % H;
  setLed(0, 0, 0);
}

// Glider (3x3)
static const int GLIDER[5][2] = {{0,1},{1,2},{2,0},{2,1},{2,2}};
// Blinker (1x3)
static const int BLINKER[3][2] = {{0,1},{1,1},{2,1}};
// Toad (2x4)
static const int TOAD[6][2] = {{1,1},{2,1},{3,1},{0,2},{1,2},{2,2}};

static void setCell(int c, int r, int v) {
  if (c >= 0 && c < COLS && r >= 0 && r < ROWS) grid[cur][c][r] = v;
}

static void addPattern(const int (*pat)[2], int n, int cx, int cy) {
  for (int i = 0; i < n; i++) setCell(cx + pat[i][0], cy + pat[i][1], 1);
}

static void seedRandom() {
  randomSeed(millis());
  for (int c = 0; c < COLS; c++)
    for (int r = 0; r < ROWS; r++)
      grid[cur][c][r] = (random(100) < 38) ? (random(4) + 1) : 0;  // ~38% density, random age 1-4 for color variety

  // Sprinkle gliders, blinkers, toads
  for (int i = 0; i < 12; i++) {
    int x = random(COLS - 4), y = random(ROWS - 4);
    switch (random(3)) {
      case 0: addPattern(GLIDER, 5, x, y); break;
      case 1: addPattern(BLINKER, 3, x, y); break;
      case 2: addPattern(TOAD, 6, x, y); break;
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);
  delay(20);

  if (!gfx->begin(40000000)) {
    Serial.println("gfx->begin() failed");
    return;
  }
  digitalWrite(TFT_BL, LOW);
  gfx->setRotation(3);

  SPI.begin(6, 7, 2, -1);  // same pins as display (ESP32-C5 default is wrong)
  setLed(0, 0, 0);        // back LED off

  seedRandom();
  draw();
  Serial.println("Game of Life running.");
}

void loop() {
  delay(80);
  step();
  draw();
}
