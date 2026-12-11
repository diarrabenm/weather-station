#include <WiFi.h>
#include "config.h"
#include "leds.h"
#include "button.h"
#include "portal.h"
#include "clock.h"
#include "mqtt_link.h"

static const unsigned long WIFI_TIMEOUT_MS = 20000;
static const unsigned long BROKER_TIMEOUT_MS = 20000;

enum class StationState { Portal, Connecting, Online };

static StationState state;
static StationConfig config;
static unsigned long connectStart = 0;
static bool wifiJoined = false;
static unsigned long wifiJoinedAt = 0;
// Once the broker has answered, the settings are known to be right: later losses
// are waited out, as the protocol asks, instead of sending the owner back to the form.
static bool brokerEverReached = false;
static bool timeAnnounced = false;

static void openPortalAfterFailure(const String& problem) {
  Serial.println(problem);
  state = StationState::Portal;
  startPortal(&config, problem);
}

static void startConnecting() {
  state = StationState::Connecting;
  connectStart = millis();
  wifiJoined = false;
}

static void resetStation() {
  mqttLinkAnnounceOffline();
  eraseEverything();
  ESP.restart();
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
    wifiJoined = false;
    if (!brokerEverReached && millis() - connectStart >= WIFI_TIMEOUT_MS) {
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

  if (!wifiJoined) {
    wifiJoined = true;
    wifiJoinedAt = millis();
    Serial.printf("Wi-Fi joined, IP %s\n", WiFi.localIP().toString().c_str());
    startClock(config.hubHost);
  }

  mqttLinkLoop();
  if (mqttLinkConnected()) {
    brokerEverReached = true;
    state = StationState::Online;
  } else if (!brokerEverReached && millis() - wifiJoinedAt >= BROKER_TIMEOUT_MS) {
    openPortalAfterFailure("Le Wi-Fi marche, mais le hub " + config.hubHost + ":" + String(config.hubPort) +
                           " ne répond pas. Vérifie l'adresse et le port.");
  }
}

static LedPattern onlinePattern() {
  switch (mqttLinkAdmission()) {
    case AdmissionStatus::Pending: return LedPattern::Waiting;
    case AdmissionStatus::Accepted: return LedPattern::Accepted;
    case AdmissionStatus::Refused:
    case AdmissionStatus::Suspended: return LedPattern::Blocked;
  }
  return LedPattern::Waiting;
}

static LedPattern patternFor(StationState s) {
  switch (s) {
    case StationState::Portal: return LedPattern::Portal;
    case StationState::Connecting: return LedPattern::Connecting;
    case StationState::Online: return onlinePattern();
  }
  return LedPattern::Portal;
}

void setup() {
  Serial.begin(115200);
  setupLeds();
  setupButton();

  if (loadConfig(config)) {
    startMqttLink(config);
    WiFi.mode(WIFI_STA);
    WiFi.begin(config.wifiSsid.c_str(), config.wifiPassword.c_str());
    Serial.printf("Joining Wi-Fi %s\n", config.wifiSsid.c_str());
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
      resetStation();
      break;
    case ButtonEvent::ShortPress:
      Serial.println("Short press");
      break;
    case ButtonEvent::None:
      break;
  }

  switch (mqttLinkTakeCommand()) {
    case HubCommand::Identify:
      startIdentify();
      break;
    case HubCommand::Reset:
      Serial.println("Reset ordered by the hub: erasing everything");
      resetStation();
      break;
    case HubCommand::None:
      break;
  }

  setLedPattern(isResetWarning() ? LedPattern::ResetWarning : patternFor(state));
  updateLeds();

  if (!timeAnnounced && clockIsSet()) {
    timeAnnounced = true;
    Serial.printf("Time from NTP: %s\n", timestamp().c_str());
  }

  switch (state) {
    case StationState::Portal:
      handlePortal();
      break;
    case StationState::Connecting:
      updateConnecting();
      break;
    case StationState::Online:
      mqttLinkLoop();
      if (!mqttLinkConnected()) {
        Serial.println("Lost the hub, retrying every 5 s");
        startConnecting();
      }
      break;
  }
}
