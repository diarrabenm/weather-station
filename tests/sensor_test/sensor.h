#pragma once
#include <Arduino.h>

void setupSensor();
bool readMeasurement(float& temperature, float& humidity);
