#pragma once
#include <Arduino.h>

enum class ButtonEvent { None, ShortPress, LongPress };

void setupButton();
ButtonEvent readButton();
bool isResetWarning();
