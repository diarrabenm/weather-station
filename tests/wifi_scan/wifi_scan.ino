#include <WiFi.h>

void setup() {
  Serial.begin(115200);
  delay(1000);
  WiFi.mode(WIFI_STA);

  int count = WiFi.scanNetworks();
  Serial.printf("%d networks visible from the ESP32 (2.4 GHz only):\n", count);
  for (int i = 0; i < count; i++) {
    // An enterprise network needs a login on top of the password: the station cannot join it.
    bool enterprise = WiFi.encryptionType(i) == WIFI_AUTH_WPA2_ENTERPRISE;
    Serial.printf("  %-32s channel %2d  signal %4d dBm%s\n", WiFi.SSID(i).c_str(),
                  WiFi.channel(i), WiFi.RSSI(i), enterprise ? "  ENTERPRISE" : "");
  }
}

void loop() {}
