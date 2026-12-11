#include "sensor.h"
#include "ranges.h"

// The DHT11 cannot answer more often: asking sooner returns the previous value or fails.
static const unsigned long READ_INTERVAL_MS = 2000;

static const uint8_t BLUES = bit(0) | bit(3);
static const uint8_t GREENS = bit(1) | bit(4);
static const uint8_t REDS = bit(2) | bit(5);

static unsigned long lastReadAt = 0;

// String(mask, BIN) drops leading zeros, which would shift the bits away from their LEDs.
static String maskToBinary(uint8_t mask) {
  String text = "0b";
  for (int i = 5; i >= 0; i--) {
    text += bitRead(mask, i) ? '1' : '0';
  }
  return text;
}

static void checkMask(float temperature, float humidity, uint8_t expected) {
  uint8_t mask = rangesMask(temperature, humidity);
  Serial.printf("%s %.1f / %.1f -> %s (expected %s)\n", mask == expected ? "OK  " : "FAIL",
                temperature, humidity, maskToBinary(mask).c_str(), maskToBinary(expected).c_str());
}

void setup() {
  Serial.begin(115200);
  // The ESP32 boots faster than the serial monitor reconnects
  delay(1000);

  setupSensor();

  checkMask(14.9f, 39.9f, BLUES);
  checkMask(15.0f, 40.0f, GREENS);
  checkMask(24.9f, 59.9f, GREENS);
  checkMask(25.0f, 60.0f, REDS);
}

void loop() {
  unsigned long now = millis();
  if (now - lastReadAt < READ_INTERVAL_MS) return;
  lastReadAt = now;

  float temperature;
  float humidity;
  if (readMeasurement(temperature, humidity)) {
    // %g prints every significant digit, so an unrounded 21.44 would show up here.
    Serial.printf("Temperature %g C, humidity %g %%, mask %s\n", temperature, humidity,
                  maskToBinary(rangesMask(temperature, humidity)).c_str());
  } else {
    Serial.println("read failed");
  }
}
