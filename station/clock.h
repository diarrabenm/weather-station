#pragma once
#include <Arduino.h>

void startClock(const String& hubHost);
bool clockIsSet();
String timestamp();
