#pragma once
#include <Arduino.h>

enum class LedPattern { Portal, Connecting, Connected, ResetWarning };

void setupLeds();
void setLedPattern(LedPattern pattern);
void updateLeds();
