/*
 * LED + Display Cycle — T-Dongle-C5
 * Screen and back LED cycle different colors (complementary: red↔cyan, green↔magenta, etc).
 * APA102 shares MOSI/SCK with display — driven via SPI (not DotStar bit-bang).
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

// Screen: warm → cool
static const uint16_t SCREEN_COLORS[] = {
  0xF800, 0xFFA0, 0x07E0, 0x001F, 0xF81F, 0x07FF, 0x0000
};
// LED: complementary (red↔cyan, green↔magenta, blue↔yellow)
static const uint8_t LED_COLORS[][3] = {
  {0, 255, 255},   // cyan  (vs red screen)
  {128, 0, 255},   // violet (vs orange screen)
  {255, 0, 255},   // magenta (vs green screen)
  {255, 255, 0},   // yellow (vs blue screen)
  {0, 255, 0},     // green (vs magenta screen)
  {255, 128, 0},   // orange (vs cyan screen)
  {0, 0, 0}        // off (vs black screen)
};
#define N_COLORS 7

// APA102 via SPI: same bus as display, MOSI=DI SCK=CI. Display CS stays high.
static void setLed(uint8_t r, uint8_t g, uint8_t b) {
  SPI.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
  // Start frame (32 zero bits)
  SPI.transfer(0x00);
  SPI.transfer(0x00);
  SPI.transfer(0x00);
  SPI.transfer(0x00);
  // LED frame: 0xE0|brightness(5), B, G, R
  SPI.transfer(0xFF);  // full brightness
  SPI.transfer(b);
  SPI.transfer(g);
  SPI.transfer(r);
  // End frame (32 ones to latch)
  SPI.transfer(0xFF);
  SPI.transfer(0xFF);
  SPI.transfer(0xFF);
  SPI.transfer(0xFF);
  SPI.endTransaction();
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

  // Use same SPI pins as display (SCK=6, MOSI=2); Arduino default is 8/10
  SPI.begin(6, 7, 2, -1);

  setLed(0, 0, 0);
  Serial.println("\n=== LED + Display: different colors (complementary) ===\n");
}

static const char* SCREEN_NAMES[] = {"Red", "Orange", "Green", "Blue", "Magenta", "Cyan", "Off"};
static const char* LED_NAMES[] = {"Cyan", "Violet", "Magenta", "Yellow", "Green", "Orange", "Off"};

void loop() {
  for (int i = 0; i < N_COLORS; i++) {
    Serial.printf("Screen:%s | LED:%s\n", SCREEN_NAMES[i], LED_NAMES[i]);
    gfx->fillScreen(SCREEN_COLORS[i]);
    setLed(LED_COLORS[i][0], LED_COLORS[i][1], LED_COLORS[i][2]);
    delay(500);
  }
}
