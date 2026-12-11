#include "button.h"

static const uint8_t BUTTON_PIN = 4;
static const unsigned long DEBOUNCE_MS = 30;
// Past this, releasing cancels instead of counting as a short press,
// so a short press can never get close to a reset.
static const unsigned long WARNING_AFTER_MS = 1000;
static const unsigned long RESET_AFTER_MS = 5000;

static bool lastRaw = false;
static unsigned long lastChange = 0;
static bool pressed = false;
static unsigned long pressStart = 0;
static bool longPressSent = false;

void setupButton() {
  // Wired between the pin and GND: the internal pull-up makes it read LOW when pressed.
  pinMode(BUTTON_PIN, INPUT_PULLUP);
}

ButtonEvent readButton() {
  bool raw = digitalRead(BUTTON_PIN) == LOW;
  unsigned long now = millis();

  if (raw != lastRaw) {
    lastRaw = raw;
    lastChange = now;
  }
  if (now - lastChange < DEBOUNCE_MS) return ButtonEvent::None;

  if (raw && !pressed) {
    pressed = true;
    pressStart = now;
    longPressSent = false;
  } else if (!raw && pressed) {
    pressed = false;
    if (now - pressStart < WARNING_AFTER_MS) return ButtonEvent::ShortPress;
  } else if (pressed && !longPressSent && now - pressStart >= RESET_AFTER_MS) {
    longPressSent = true;
    return ButtonEvent::LongPress;
  }
  return ButtonEvent::None;
}

bool isResetWarning() {
  return pressed && millis() - pressStart >= WARNING_AFTER_MS;
}
