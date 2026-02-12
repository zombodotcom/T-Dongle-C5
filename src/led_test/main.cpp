/*
 * LED Test — T-Dongle-C5
 * NO DISPLAY. Isolated test to figure out back LED pins and protocol.
 * Cycles through configs every 4s. Watch Serial and LED — when LED is steady/off, that config works.
 */

#include <Arduino.h>
#include <Adafruit_DotStar.h>
#include <Adafruit_NeoPixel.h>

// Known: DI=2, CI=7. Test both APA102 (2,7), APA102 (2,6), and WS2812 on 2.
#define DI_PIN 2
#define CI_PIN 7

// APA102: DI=2, CI=7
static Adafruit_DotStar apa102_2_7(1, DI_PIN, CI_PIN, DOTSTAR_BRG);
// APA102: DI=2, CI=6 (SCK)
static Adafruit_DotStar apa102_2_6(1, DI_PIN, 6, DOTSTAR_BRG);
// WS2812: single wire on DI
static Adafruit_NeoPixel ws2812(1, DI_PIN, NEO_GRB + NEO_KHZ800);

enum Config { APA102_2_7, APA102_2_6, WS2812_DI2, N_CONFIGS };

void setOff_APA102(Adafruit_DotStar& strip) {
  strip.begin();
  strip.setPixelColor(0, 0);
  strip.show();
}

void setColor_APA102(Adafruit_DotStar& strip, uint8_t r, uint8_t g, uint8_t b) {
  strip.setPixelColor(0, r, g, b);
  strip.show();
}

void setOff_WS2812(Adafruit_NeoPixel& strip) {
  strip.begin();
  strip.setPixelColor(0, 0);
  strip.show();
}

void setColor_WS2812(Adafruit_NeoPixel& strip, uint8_t r, uint8_t g, uint8_t b) {
  strip.setPixelColor(0, r, g, b);
  strip.show();
}

void runConfig(Config c) {
  switch (c) {
    case APA102_2_7:
      Serial.println(">>> APA102 DI=2 CI=7 (BLUE 2s, then OFF)");
      setColor_APA102(apa102_2_7, 0, 0, 255);
      delay(2000);
      setOff_APA102(apa102_2_7);
      break;
    case APA102_2_6:
      Serial.println(">>> APA102 DI=2 CI=6 (BLUE 2s, then OFF)");
      setColor_APA102(apa102_2_6, 0, 0, 255);
      delay(2000);
      setOff_APA102(apa102_2_6);
      break;
    case WS2812_DI2:
      Serial.println(">>> WS2812 DI=2 only (BLUE 2s, then OFF)");
      setColor_WS2812(ws2812, 0, 0, 255);
      delay(2000);
      setOff_WS2812(ws2812);
      break;
    default:
      break;
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n\n=== T-Dongle-C5 LED Test (no display) ===");
  Serial.println("Cycles: APA102(2,7) -> APA102(2,6) -> WS2812(2)");
  Serial.println("When LED shows steady BLUE then OFF, that config works.\n");
}

void loop() {
  for (int i = 0; i < N_CONFIGS; i++) {
    runConfig((Config)i);
    delay(2000);  // hold OFF 2s between configs
  }
}
