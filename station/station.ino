#include <WiFi.h>
#include "config.h"
#include "leds.h"
#include "button.h"
#include "portal.h"

static const unsigned long WIFI_TIMEOUT_MS = 20000;
static const uint16_t HUB_TIMEOUT_MS = 3000;
static const uint8_t HUB_MAX_ATTEMPTS = 3;

enum class StationState { Portal, Connecting, Connected };

static StationState state;
static StationConfig config;
static unsigned long connectStart = 0;
static uint8_t hubAttempts = 0;

static void openPortalAfterFailure(const String& problem) {
  Serial.println(problem);
  state = StationState::Portal;
  startPortal(&config, problem);
}

static void startConnecting() {
  state = StationState::Connecting;
  connectStart = millis();
  hubAttempts = 0;
  Serial.printf("Joining Wi-Fi %s\n", config.wifiSsid.c_str());
}

// Until the protocol is written, "reaching the hub" means opening a TCP
// connection to its address and port. The MQTT connection will replace this.
static bool hubReachable() {
  WiFiClient client;
  bool ok = client.connect(config.hubHost.c_str(), config.hubPort, HUB_TIMEOUT_MS);
  client.stop();
  return ok;
}

// WiFi.status() cannot be trusted to tell a wrong name from a wrong password:
// with a misspelled name it was observed reporting a refused connection.
// A scan settles it.
static bool networkVisible(const String& ssid) {
  WiFi.disconnect();
  int count = WiFi.scanNetworks();
  for (int i = 0; i < count; i++) {
    if (WiFi.SSID(i) == ssid) return true;
  }
  return false;
}

static void updateConnecting() {
  if (WiFi.status() != WL_CONNECTED) {
    if (millis() - connectStart >= WIFI_TIMEOUT_MS) {
      if (!networkVisible(config.wifiSsid)) {
        openPortalAfterFailure("Le Wi-Fi « " + config.wifiSsid + " » est introuvable. Vérifie son nom "
                               "(majuscules comprises) : la station ne voit que les réseaux 2,4 GHz.");
      } else {
        openPortalAfterFailure("Le Wi-Fi « " + config.wifiSsid +
                               " » a refusé la connexion. Vérifie le mot de passe.");
      }
    }
    return;
  }

  if (hubReachable()) {
    Serial.printf("Wi-Fi joined (IP %s), hub %s:%u reachable\n",
                  WiFi.localIP().toString().c_str(), config.hubHost.c_str(), config.hubPort);
    state = StationState::Connected;
  } else if (++hubAttempts >= HUB_MAX_ATTEMPTS) {
    openPortalAfterFailure("Le Wi-Fi marche, mais le hub " + config.hubHost + ":" +
                           String(config.hubPort) + " ne répond pas. Vérifie l'adresse et le port.");
  }
}

static LedPattern patternFor(StationState s) {
  switch (s) {
    case StationState::Portal: return LedPattern::Portal;
    case StationState::Connecting: return LedPattern::Connecting;
    case StationState::Connected: return LedPattern::Connected;
  }
  return LedPattern::Portal;
}

void setup() {
  Serial.begin(115200);
  setupLeds();
  setupButton();

  if (loadConfig(config)) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(config.wifiSsid.c_str(), config.wifiPassword.c_str());
    startConnecting();
  } else {
    state = StationState::Portal;
    startPortal(nullptr, "");
  }
}

void loop() {
  switch (readButton()) {
    case ButtonEvent::LongPress:
      Serial.println("Long press: erasing everything");
      eraseEverything();
      ESP.restart();
      break;
    case ButtonEvent::ShortPress:
      Serial.println("Short press");
      break;
    case ButtonEvent::None:
      break;
  }

  setLedPattern(isResetWarning() ? LedPattern::ResetWarning : patternFor(state));
  updateLeds();

  switch (state) {
    case StationState::Portal:
      handlePortal();
      break;
    case StationState::Connecting:
      updateConnecting();
      break;
    case StationState::Connected:
      // The ESP32 rejoins a lost Wi-Fi by itself; we only show it on the LEDs.
      if (WiFi.status() != WL_CONNECTED) startConnecting();
      break;
  }
}
