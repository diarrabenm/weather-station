#pragma once
#include "config.h"

enum class AdmissionStatus { Pending, Accepted, Refused, Suspended };
enum class HubCommand { None, Identify, Reset };

// config must outlive the link: the hub address is kept by pointer, and
// config messages from the hub are written into it.
void startMqttLink(StationConfig& config);
void mqttLinkLoop();
bool mqttLinkConnected();
AdmissionStatus mqttLinkAdmission();
HubCommand mqttLinkTakeCommand();
void mqttLinkAnnounceOffline();
