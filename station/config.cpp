#include "config.h"
#include <Preferences.h>

static const char* NAMESPACE = "station";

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
  storage.putBool("configured", true);
  storage.end();
}

void eraseEverything() {
  Preferences storage;
  storage.begin(NAMESPACE, false);
  storage.clear();
  storage.end();
}
