#include "leds.h"

// Order matters for the chaser: temperature blue, green, red, then humidity blue, green, red.
static const uint8_t LED_PINS[6] = {16, 17, 18, 19, 21, 22};

static const uint8_t BLUES = bit(0) | bit(3);
static const uint8_t GREENS = bit(1) | bit(4);
static const uint8_t REDS = bit(2) | bit(5);

static LedPattern currentPattern = LedPattern::Portal;
static unsigned long patternStart = 0;

static void showMask(uint8_t mask) {
  for (uint8_t i = 0; i < 6; i++) {
    digitalWrite(LED_PINS[i], bitRead(mask, i) ? HIGH : LOW);
  }
}

void setupLeds() {
  for (uint8_t pin : LED_PINS) {
    pinMode(pin, OUTPUT);
  }
  showMask(0);
}

void setLedPattern(LedPattern pattern) {
  // Restarting the timer on every call would freeze the blinking.
  if (pattern == currentPattern) return;
  currentPattern = pattern;
  patternStart = millis();
}

void updateLeds() {
  unsigned long elapsed = millis() - patternStart;
  switch (currentPattern) {
    case LedPattern::Portal:
      showMask((elapsed / 500) % 2 == 0 ? BLUES : 0);
      break;
    case LedPattern::Connecting:
      showMask(bit((elapsed / 150) % 6));
      break;
    case LedPattern::Connected:
      showMask(GREENS);
      break;
    case LedPattern::ResetWarning:
      showMask((elapsed / 100) % 2 == 0 ? REDS : 0);
      break;
  }
}
