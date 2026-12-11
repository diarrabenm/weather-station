#include "portal.h"
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>

// A station that failed to connect retries on its own if nobody touches the form,
// in case the problem was the router or the hub being down, not its settings.
static const unsigned long RETRY_AFTER_MS = 5UL * 60 * 1000;

static WebServer server(80);
// Answers every DNS name with the station's address, so phones open the form by themselves.
static DNSServer dns;

static bool hasPrevious = false;
static StationConfig previousConfig;
static String startupProblem;
static String apName;
static unsigned long lastActivity = 0;
static unsigned long restartAt = 0;

static String htmlEscape(const String& text) {
  String out;
  for (char c : text) {
    switch (c) {
      case '&': out += "&amp;"; break;
      case '<': out += "&lt;"; break;
      case '>': out += "&gt;"; break;
      case '"': out += "&quot;"; break;
      case '\'': out += "&#39;"; break;
      default: out += c;
    }
  }
  return out;
}

static String pageStart() {
  return String(
    "<!DOCTYPE html><html lang=\"fr\"><head><meta charset=\"utf-8\">"
    "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
    "<title>") + apName + "</title><style>"
    "body{font-family:system-ui,sans-serif;font-size:18px;margin:0 auto;padding:16px;max-width:480px;color:#111}"
    "h1{font-size:22px}"
    "label{display:block;margin-top:16px}"
    "input{display:block;width:100%;box-sizing:border-box;font-size:18px;padding:10px;margin-top:4px;border:1px solid #777}"
    "small{color:#555}"
    "button{width:100%;font-size:18px;padding:14px;margin-top:28px;border:0;background:#1f4e79;color:#fff}"
    ".problem{border-left:4px solid #b3261e;background:#fbe9e7;padding:8px 12px}"
    "</style></head><body><h1>" + apName + "</h1>";
}

static String field(const char* label, const char* name, const String& value, const char* extra) {
  return String("<label>") + label + "<input name=\"" + name + "\" value=\"" + htmlEscape(value) +
         "\" " + extra + "></label>";
}

// The port is passed as typed, so a rejected value stays visible next to its error.
static void sendForm(const StationConfig& values, const String& portText, const String& problems) {
  String html = pageStart();
  if (problems.length() > 0) {
    html += "<div class=\"problem\">" + problems + "</div>";
  }
  html += "<form method=\"post\" action=\"/save\">";
  html += field("Nom du Wi-Fi", "ssid", values.wifiSsid, "maxlength=\"32\" autocapitalize=\"none\"");
  html += "<label>Mot de passe du Wi-Fi<input name=\"password\" type=\"password\" maxlength=\"63\">";
  if (hasPrevious) {
    html += "<small>Laisse vide pour garder le mot de passe actuel.</small>";
  }
  html += "</label>";
  html += field("Adresse du hub", "host", values.hubHost, "autocapitalize=\"none\" inputmode=\"url\"");
  html += field("Port du hub", "port", portText, "inputmode=\"numeric\"");
  html += field("Nom de la station", "name", values.name, "maxlength=\"32\"");
  html += field("Lieu", "location", values.location, "maxlength=\"32\"");
  html += "<button>Enregistrer et redémarrer</button></form></body></html>";
  server.send(200, "text/html; charset=utf-8", html);
}

static void handleRoot() {
  lastActivity = millis();
  if (hasPrevious) {
    sendForm(previousConfig, String(previousConfig.hubPort), htmlEscape(startupProblem));
  } else {
    StationConfig blank{"", "", "", 0, "", "", 0};
    sendForm(blank, "1883", "");
  }
}

static void handleSave() {
  lastActivity = millis();
  StationConfig submitted;
  submitted.wifiSsid = server.arg("ssid");
  submitted.wifiPassword = server.arg("password");
  submitted.hubHost = server.arg("host");
  submitted.name = server.arg("name");
  submitted.location = server.arg("location");
  submitted.hubHost.trim();
  submitted.name.trim();
  submitted.location.trim();

  String portText = server.arg("port");
  portText.trim();
  long port = portText.toInt();
  bool portIsNumber = portText.length() > 0;
  for (char c : portText) {
    if (!isDigit(c)) portIsNumber = false;
  }
  submitted.hubPort = (portIsNumber && port >= 1 && port <= 65535) ? port : 0;
  // The interval is the hub's to set: the form only keeps the current one.
  submitted.intervalSeconds = hasPrevious ? previousConfig.intervalSeconds : 60;

  if (submitted.wifiPassword.length() == 0 && hasPrevious) {
    submitted.wifiPassword = previousConfig.wifiPassword;
  }

  String problems;
  if (submitted.wifiSsid.length() == 0) problems += "Le nom du Wi-Fi est vide.<br>";
  if (submitted.wifiPassword.length() < 8) problems += "Le mot de passe du Wi-Fi doit faire au moins 8 caractères.<br>";
  if (submitted.hubHost.length() == 0) problems += "L'adresse du hub est vide : recopie celle écrite au tableau.<br>";
  if (submitted.hubPort == 0) problems += "Le port doit être un nombre entre 1 et 65535, par exemple 1883.<br>";
  if (!isValidText(submitted.name)) problems += "Le nom de la station doit faire de 1 à 32 caractères (une lettre accentuée compte pour 2).<br>";
  if (!isValidText(submitted.location)) problems += "Le lieu doit faire de 1 à 32 caractères (une lettre accentuée compte pour 2).<br>";

  if (problems.length() > 0) {
    Serial.println("Form rejected");
    sendForm(submitted, portText, problems);
    return;
  }

  saveConfig(submitted);
  Serial.println("Configuration saved, restarting");
  server.send(200, "text/html; charset=utf-8",
              pageStart() + "<p>Enregistré. La station redémarre et rejoint « " +
                  htmlEscape(submitted.wifiSsid) + " ». Ce réseau Wi-Fi va disparaître.</p></body></html>");
  // Restart a moment later so the confirmation page reaches the phone first.
  restartAt = millis() + 1000;
}

static void handleUnknown() {
  server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/");
  server.send(302, "text/plain", "");
}

void startPortal(const StationConfig* previous, const String& problem) {
  hasPrevious = previous != nullptr;
  if (hasPrevious) previousConfig = *previous;
  startupProblem = problem;

  // Named as the protocol requires, so the owner finds the station in the Wi-Fi list.
  apName = "station-" + stationId().substring(6);

  WiFi.disconnect(true);
  WiFi.mode(WIFI_AP);
  WiFi.softAP(apName.c_str());
  dns.start(53, "*", WiFi.softAPIP());

  server.on("/", HTTP_GET, handleRoot);
  server.on("/save", HTTP_POST, handleSave);
  server.onNotFound(handleUnknown);
  server.begin();

  lastActivity = millis();
  Serial.printf("Access point %s open, form at http://%s/\n",
                apName.c_str(), WiFi.softAPIP().toString().c_str());
}

void handlePortal() {
  dns.processNextRequest();
  server.handleClient();

  if (restartAt != 0 && millis() >= restartAt) {
    ESP.restart();
  }
  if (hasPrevious && millis() - lastActivity >= RETRY_AFTER_MS) {
    Serial.println("Nobody changed the form, retrying with the saved configuration");
    ESP.restart();
  }
}
