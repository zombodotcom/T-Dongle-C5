/*
 * T-Dongle-C5 Hello Display
 * LILYGO T-Dongle-C5 (ESP32-C5 + 0.96" ST7735 80x160)
 * Arduino + Arduino_GFX. Centered "hello Kayla" with a short color test.
 *
 * Until LilyGO publish official support, this is a community example.
 * Display driver: Arduino_GFX by moononournation
 * https://github.com/moononournation/Arduino_GFX
 */

#include <Arduino.h>
#include <Arduino_GFX_Library.h>

// Pins from the C5 product image
static constexpr int TFT_CS   = 10;  // IO10
static constexpr int TFT_SCK  = 6;   // IO06
static constexpr int TFT_MOSI = 2;   // IO02
static constexpr int TFT_MISO = 7;   // IO07 (not really used)
static constexpr int TFT_DC   = 3;   // IO03 (RS / D-C)
static constexpr int TFT_RST  = 1;   // IO01
static constexpr int TFT_BL   = 0;   // IO00 (backlight, active-LOW)

Arduino_DataBus *bus = new Arduino_ESP32SPI(
  TFT_DC, TFT_CS, TFT_SCK, TFT_MOSI, TFT_MISO, FSPI, true);

Arduino_GFX *gfx = new Arduino_ST7735(
  bus, TFT_RST, 0, true, 80, 160,
  26, 1, 26, 1, true);

void setup()
{
  Serial.begin(115200);
  while (!Serial && millis() < 2000) {}
  Serial.println("\nT-Dongle-C5 Hello Display");

  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);
  delay(20);

  if (!gfx->begin(40000000)) {
    Serial.println("gfx->begin() failed");
    return;
  }

  digitalWrite(TFT_BL, LOW);
  gfx->setRotation(3);

  gfx->fillScreen(0xF800);
  delay(500);
  gfx->fillScreen(0x07E0);
  delay(500);
  gfx->fillScreen(0x001F);
  delay(500);
  gfx->fillScreen(0x0000);

  const char *msg = "hello Kayla";
  gfx->setTextWrap(true);
  gfx->setTextColor(0x07E0, 0x0000);
  gfx->setTextSize(2);

  int16_t x1, y1;
  uint16_t w, h;
  gfx->getTextBounds(msg, 0, 0, &x1, &y1, &w, &h);
  int16_t x = (gfx->width()  - (int16_t)w) / 2;
  int16_t y = (gfx->height() - (int16_t)h) / 2;

  gfx->setCursor(x, y);
  gfx->print(msg);

  Serial.println("Done. You should see 'hello Kayla' on the display.");
}

void loop()
{
}
