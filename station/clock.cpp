#include "clock.h"
#include <time.h>

// 2026-01-01T00:00:00Z. Until NTP answers, the ESP32 clock counts from 1970.
static const time_t EARLIEST_VALID_TIME = 1767225600;

// The hub comes first: WIFI_Events blocks NTP towards the Internet.
// configTime keeps the pointer to the name, so hubHost must outlive the station.
void startClock(const String& hubHost) {
  configTime(0, 0, hubHost.c_str(), "pool.ntp.org");
}

bool clockIsSet() {
  return time(nullptr) >= EARLIEST_VALID_TIME;
}

String timestamp() {
  time_t now = time(nullptr);
  char text[21];
  strftime(text, sizeof(text), "%Y-%m-%dT%H:%M:%SZ", gmtime(&now));
  return text;
}
