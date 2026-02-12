/*
 * LED Test — T-Dongle-C5
 * NO DISPLAY. APA102 DI=2 CI=6 — cycles R, G, B, Yellow, Cyan, Magenta, Off.
 */

#include <Arduino.h>
#include <Adafruit_DotStar.h>

static Adafruit_DotStar rgbLed(1, 2, 6, DOTSTAR_BRG);

static const uint8_t COLORS[][3] = {
  {255, 0, 0},    // Red
  {0, 255, 0},    // Green
  {0, 0, 255},    // Blue
  {255, 255, 0},  // Yellow
  {0, 255, 255},  // Cyan
  {255, 0, 255},  // Magenta
  {0, 0, 0},      // Off
};
#define N_COLORS 7

void setup() {
  Serial.begin(115200);
  delay(500);
  pinMode(0, OUTPUT);  // TFT_BL active-LOW
  digitalWrite(0, HIGH);  // backlight OFF
  rgbLed.begin();
  Serial.println("\n\n=== T-Dongle-C5 LED Cycle (R G B Y C M Off) ===\n");
}

void loop() {
  for (int i = 0; i < N_COLORS; i++) {
    rgbLed.setPixelColor(0, COLORS[i][0], COLORS[i][1], COLORS[i][2]);
    rgbLed.show();
    delay(500);
  }
}
