#include "config.h"
#include <Preferences.h>
#include <esp_mac.h>

static const char* NAMESPACE = "station";
static const uint16_t DEFAULT_INTERVAL_S = 60;
static const size_t MAX_TEXT_BYTES = 32;

bool loadConfig(StationConfig& config) {
  Preferences storage;
  storage.begin(NAMESPACE, true);
  bool complete = storage.getBool("configured", false);
  if (complete) {
    config.wifiSsid = storage.getString("ssid");
    config.wifiPassword = storage.getString("password");
    config.hubHost = storage.getString("host");
    config.hubPort = storage.getUShort("port");
    config.name = storage.getString("name");
    config.location = storage.getString("location");
    config.intervalSeconds = storage.getUShort("interval", DEFAULT_INTERVAL_S);
  }
  storage.end();
  return complete;
}

void saveConfig(const StationConfig& config) {
  Preferences storage;
  storage.begin(NAMESPACE, false);
  // The flag is removed first and written last: if power is cut in between,
  // the station boots unconfigured instead of with half a configuration.
  storage.remove("configured");
  storage.putString("ssid", config.wifiSsid);
  storage.putString("password", config.wifiPassword);
  storage.putString("host", config.hubHost);
  storage.putUShort("port", config.hubPort);
  storage.putString("name", config.name);
  storage.putString("location", config.location);
  storage.putUShort("interval", config.intervalSeconds);
  storage.putBool("configured", true);
  storage.end();
}

void eraseEverything() {
  Preferences storage;
  storage.begin(NAMESPACE, false);
  storage.clear();
  storage.end();
}

// The protocol identifies a station by the MAC of its Wi-Fi station interface,
// never the access point one, which differs by one.
String stationId() {
  uint8_t mac[6];
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
  char id[13];
  snprintf(id, sizeof(id), "%02x%02x%02x%02x%02x%02x", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  return id;
}

// String::length() counts bytes, which is what the protocol limits:
// an accented letter takes two of the 32.
bool isValidText(const String& text) {
  if (text.length() == 0 || text.length() > MAX_TEXT_BYTES) return false;
  for (char c : text) {
    uint8_t byte = c;
    if (byte < 0x20 || byte == 0x7f) return false;
  }
  return true;
}
