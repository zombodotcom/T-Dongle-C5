// T-Dongle-C5 (ESP32-C5 + 0.96" ST7735 80x160)
// Arduino-only version using Arduino_GFX, modeled after LilyGO's S3 style.
// Target: once this works, we can trivially change the text to whatever you want.

#include <Arduino.h>
#include <Arduino_GFX_Library.h>

// Pins from the C5 product image
static constexpr int TFT_CS   = 10;  // IO10
static constexpr int TFT_SCK  = 6;   // IO06
static constexpr int TFT_MOSI = 2;   // IO02
static constexpr int TFT_MISO = 7;   // IO07 (not really used)
static constexpr int TFT_DC   = 3;   // IO03 (RS / D-C)
static constexpr int TFT_RST  = 1;   // IO01
static constexpr int TFT_BL   = 0;   // IO00 (backlight, likely active-LOW)

// Use ESP32 FSPI via Arduino_GFX
Arduino_DataBus *bus = new Arduino_ESP32SPI(
  TFT_DC /* dc */, TFT_CS /* cs */, TFT_SCK /* sck */,
  TFT_MOSI /* mosi */, TFT_MISO /* miso */, FSPI /* spi */, true);

// 80x160 ST7735 IPS, BGR color order.
// The 0.96" 80x160 panels usually have a 26/1/26/1 pixel offset window.
Arduino_GFX *gfx = new Arduino_ST7735(
  bus,
  TFT_RST,
  0,          // rotation (we'll set)
  true,       // ips
  80, 160,    // width, height (80x160)
  26, 1,      // col_offset1, row_offset1
  26, 1,      // col_offset2, row_offset2
  true
);

void setup()
{
  Serial.begin(115200);
  while (!Serial && millis() < 2000) {}
  Serial.println("\nT-Dongle-C5 Arduino_GFX bring-up");

  // Assume active-LOW backlight (same as S3): HIGH = off, LOW = on
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);     // start off
  delay(20);

  if (!gfx->begin(40000000)) {    // 40 MHz SPI
    Serial.println("gfx->begin() failed");
    return;
  }

  // Turn backlight fully on
  digitalWrite(TFT_BL, LOW);

  // Orientation: try 3 first (commonly correct for 80x160 sticks)
  // If text looks rotated weird, try 0/1/2.
  gfx->setRotation(3); 

  // Full-screen color test
  gfx->fillScreen(0xF800);   // red
  delay(500);
  gfx->fillScreen(0x07E0);   // green
  delay(500);
  gfx->fillScreen(0x001F);   // blue
  delay(500);
  gfx->fillScreen(0x0000);   // black

  // Draw centered "hello Kayla"
  const char *msg = "hello Kayla";
  gfx->setTextWrap(true);
  gfx->setTextColor(0x07E0 /* green */, 0x0000 /* black */);
  gfx->setTextSize(2);

  int16_t x1, y1;
  uint16_t w, h;
  gfx->getTextBounds(msg, 0, 0, &x1, &y1, &w, &h);

  int16_t x = (gfx->width()  - (int16_t)w) / 2;
  int16_t y = (gfx->height() - (int16_t)h) / 2;

  gfx->setCursor(x, y);
  gfx->print(msg);

  Serial.println("If wiring matches image, you should see 'hello Kayla'.");
}

void loop()
{
}

