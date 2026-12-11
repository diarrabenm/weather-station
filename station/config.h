#pragma once
#include <Arduino.h>

struct StationConfig {
  String wifiSsid;
  String wifiPassword;
  String hubHost;
  uint16_t hubPort;
  String name;
  String location;
  uint16_t intervalSeconds;
};

bool loadConfig(StationConfig& config);
void saveConfig(const StationConfig& config);
void eraseEverything();
String stationId();
bool isValidText(const String& text);
