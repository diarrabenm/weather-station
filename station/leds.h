#pragma once
#include <Arduino.h>

enum class LedPattern { Portal, Connecting, Waiting, Accepted, Blocked, ResetWarning };

void setupLeds();
void setLedPattern(LedPattern pattern);
void startIdentify();
void updateLeds();
