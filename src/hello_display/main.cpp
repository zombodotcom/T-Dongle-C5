/*
 * T-Dongle-C5 Hello Display
 * Color test + "hello Kayla" centered on ST7735.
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

  SPI.begin(6, 7, 2, -1);  // same pins as display (ESP32-C5 default is wrong)
  setLed(0, 0, 0);         // back LED off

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
  setLed(0, 0, 0);

  Serial.println("Done. You should see 'hello Kayla' on the display.");
}

void loop()
{
}
