#include "mqtt_link.h"
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

static const char* PROTOCOL_VERSION = "1.0";
static const uint16_t KEEPALIVE_S = 15;
static const unsigned long RECONNECT_EVERY_MS = 5000;
static const unsigned long REQUEST_EVERY_MS = 30000;
static const size_t MAX_PAYLOAD_BYTES = 200;
static const char* OFFLINE = "{\"state\":\"offline\"}";

static WiFiClient network;
static PubSubClient mqtt(network);
static StationConfig* stationConfig = nullptr;
static String id;
static String topicRoot;
static AdmissionStatus admission = AdmissionStatus::Pending;
static HubCommand pendingCommand = HubCommand::None;
static bool connectAttempted = false;
static unsigned long lastConnectAttempt = 0;
static unsigned long lastRequest = 0;

static String topic(const char* leaf) {
  return topicRoot + leaf;
}

static void publishRequest() {
  JsonDocument request;
  request["protocol"] = PROTOCOL_VERSION;
  request["name"] = stationConfig->name;
  request["location"] = stationConfig->location;
  char payload[MAX_PAYLOAD_BYTES + 1];
  serializeJson(request, payload, sizeof(payload));
  mqtt.publish(topic("request").c_str(), payload, false);
  lastRequest = millis();
  Serial.printf("Admission request sent: %s\n", payload);
}

// The protocol wants all the listed fields and only them, in a JSON object of at most 200 bytes.
static bool parseMessage(const byte* payload, unsigned int length, JsonDocument& message, size_t fieldCount) {
  if (length > MAX_PAYLOAD_BYTES) return false;
  if (deserializeJson(message, payload, length)) return false;
  return message.is<JsonObject>() && message.size() == fieldCount;
}

static void handleConfig(const byte* payload, unsigned int length) {
  JsonDocument message;
  if (!parseMessage(payload, length, message, 3) || !message["name"].is<const char*>() ||
      !message["location"].is<const char*>() || !message["interval_s"].is<int>()) {
    Serial.println("Ignoring malformed config");
    return;
  }
  String name = message["name"].as<const char*>();
  String location = message["location"].as<const char*>();
  int interval = message["interval_s"];
  if (!isValidText(name) || !isValidText(location) || interval < 5 || interval > 3600) {
    Serial.println("Ignoring config with out-of-range values");
    return;
  }
  stationConfig->name = name;
  stationConfig->location = location;
  stationConfig->intervalSeconds = interval;
  saveConfig(*stationConfig);
  Serial.printf("Config applied: %s, %s, every %d s\n", name.c_str(), location.c_str(), interval);
}

static void handleAdmission(const byte* payload, unsigned int length) {
  JsonDocument message;
  if (!parseMessage(payload, length, message, 1) || !message["status"].is<const char*>()) {
    Serial.println("Ignoring malformed admission");
    return;
  }
  String status = message["status"].as<const char*>();
  if (status == "accepted") {
    admission = AdmissionStatus::Accepted;
  } else if (status == "refused") {
    admission = AdmissionStatus::Refused;
  } else if (status == "suspended") {
    admission = AdmissionStatus::Suspended;
  } else if (status == "deleted") {
    admission = AdmissionStatus::Pending;
    publishRequest();
  } else {
    Serial.println("Ignoring unknown admission status");
    return;
  }
  Serial.printf("Admission: %s\n", status.c_str());
}

static void handleCommand(const byte* payload, unsigned int length) {
  JsonDocument message;
  if (!parseMessage(payload, length, message, 1) || !message["command"].is<const char*>()) {
    Serial.println("Ignoring malformed command");
    return;
  }
  String command = message["command"].as<const char*>();
  if (command == "identify") {
    pendingCommand = HubCommand::Identify;
  } else if (command == "reset") {
    pendingCommand = HubCommand::Reset;
  }
  Serial.printf("Command: %s\n", command.c_str());
}

static void onMessage(char* receivedTopic, byte* payload, unsigned int length) {
  // An empty message only clears a retained one on the broker: nothing to apply.
  if (length == 0) return;
  String leaf = String(receivedTopic).substring(topicRoot.length());
  if (leaf == "config") {
    handleConfig(payload, length);
  } else if (leaf == "admission") {
    handleAdmission(payload, length);
  } else if (leaf == "command") {
    handleCommand(payload, length);
  }
}

static void connectToBroker() {
  connectAttempted = true;
  lastConnectAttempt = millis();
  admission = AdmissionStatus::Pending;

  // The broker publishes this offline message for us if we vanish without saying goodbye.
  if (!mqtt.connect(id.c_str(), topic("availability").c_str(), 0, true, OFFLINE)) {
    Serial.printf("Hub broker unreachable (MQTT state %d), retrying in 5 s\n", mqtt.state());
    return;
  }
  Serial.println("Connected to the hub broker");

  // The broker replays retained messages in subscription order: config before admission
  // means the station knows its name and interval before it learns it is accepted.
  mqtt.subscribe(topic("config").c_str(), 1);
  mqtt.subscribe(topic("admission").c_str(), 1);
  mqtt.subscribe(topic("command").c_str(), 1);
  mqtt.publish(topic("availability").c_str(), "{\"state\":\"online\"}", true);
  publishRequest();
}

void startMqttLink(StationConfig& config) {
  stationConfig = &config;
  id = stationId();
  topicRoot = "weather/stations/" + id + "/";
  mqtt.setServer(config.hubHost.c_str(), config.hubPort);
  mqtt.setKeepAlive(KEEPALIVE_S);
  mqtt.setCallback(onMessage);
  Serial.printf("Station id %s\n", id.c_str());
}

void mqttLinkLoop() {
  if (!mqtt.connected()) {
    admission = AdmissionStatus::Pending;
    if (!connectAttempted || millis() - lastConnectAttempt >= RECONNECT_EVERY_MS) {
      connectToBroker();
    }
    return;
  }
  mqtt.loop();
  if (admission == AdmissionStatus::Pending && millis() - lastRequest >= REQUEST_EVERY_MS) {
    publishRequest();
  }
}

bool mqttLinkConnected() {
  return mqtt.connected();
}

AdmissionStatus mqttLinkAdmission() {
  return admission;
}

HubCommand mqttLinkTakeCommand() {
  HubCommand command = pendingCommand;
  pendingCommand = HubCommand::None;
  return command;
}

// A clean disconnect does not trigger the Last Will, so a station that resets
// has to say it is leaving by itself.
void mqttLinkAnnounceOffline() {
  if (!mqtt.connected()) return;
  mqtt.publish(topic("availability").c_str(), OFFLINE, true);
  mqtt.disconnect();
}
