#include "leds.h"

// Order matters for the chaser: temperature blue, green, red, then humidity blue, green, red.
static const uint8_t LED_PINS[6] = {16, 17, 18, 19, 21, 22};

static const uint8_t ALL = 0x3f;
static const uint8_t BLUES = bit(0) | bit(3);
static const uint8_t GREENS = bit(1) | bit(4);
static const uint8_t REDS = bit(2) | bit(5);

static const unsigned long IDENTIFY_MS = 10000;

static LedPattern currentPattern = LedPattern::Portal;
static unsigned long patternStart = 0;
static bool identifying = false;
static unsigned long identifyStart = 0;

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

void startIdentify() {
  identifying = true;
  identifyStart = millis();
}

void updateLeds() {
  unsigned long now = millis();
  if (identifying && now - identifyStart >= IDENTIFY_MS) identifying = false;

  // A reset warning wins over identify: the person holding the button must see it.
  if (identifying && currentPattern != LedPattern::ResetWarning) {
    showMask((now / 250) % 2 == 0 ? ALL : 0);
    return;
  }

  unsigned long elapsed = now - patternStart;
  switch (currentPattern) {
    case LedPattern::Portal:
      showMask((elapsed / 500) % 2 == 0 ? BLUES : 0);
      break;
    case LedPattern::Connecting:
      showMask(bit((elapsed / 150) % 6));
      break;
    case LedPattern::Waiting:
      showMask((elapsed / 1000) % 2 == 0 ? GREENS : 0);
      break;
    case LedPattern::Accepted:
      showMask(GREENS);
      break;
    case LedPattern::Blocked:
      showMask(elapsed % 2000 < 150 ? GREENS : 0);
      break;
    case LedPattern::ResetWarning:
      showMask((elapsed / 100) % 2 == 0 ? REDS : 0);
      break;
  }
}
