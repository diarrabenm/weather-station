#include "sensor.h"
#include <DHT.h>

static const uint8_t SENSOR_PIN = 23;

static DHT dht(SENSOR_PIN, DHT11);

// The hub's v1.0 spec refuses more than one decimal, such as 21.44.
static float roundToTenth(float value) {
  return roundf(value * 10.0f) / 10.0f;
}

void setupSensor() {
  dht.begin();
}

bool readMeasurement(float& temperature, float& humidity) {
  float rawTemperature = dht.readTemperature();
  float rawHumidity = dht.readHumidity();
  // The library has no error code: a failed exchange with the sensor comes back as NaN.
  if (isnan(rawTemperature) || isnan(rawHumidity)) return false;
  temperature = roundToTenth(rawTemperature);
  humidity = roundToTenth(rawHumidity);
  return true;
}
