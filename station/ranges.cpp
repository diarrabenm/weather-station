#include "ranges.h"

static const float TEMPERATURE_GREEN_FROM = 15.0f;
static const float TEMPERATURE_RED_FROM = 25.0f;
static const float HUMIDITY_GREEN_FROM = 40.0f;
static const float HUMIDITY_RED_FROM = 60.0f;

static const uint8_t HUMIDITY_FIRST_BIT = 3;

// Each band includes its lower limit, so a value sitting exactly on a limit
// lights one LED, never two and never none.
static uint8_t bandIndex(float value, float greenFrom, float redFrom) {
  if (value < greenFrom) return 0;
  if (value < redFrom) return 1;
  return 2;
}

uint8_t rangesMask(float temperature, float humidity) {
  // Same bit order as LED_PINS in leds.cpp, so the mask can be shown as is.
  return bit(bandIndex(temperature, TEMPERATURE_GREEN_FROM, TEMPERATURE_RED_FROM)) |
         bit(HUMIDITY_FIRST_BIT + bandIndex(humidity, HUMIDITY_GREEN_FROM, HUMIDITY_RED_FROM));
}
