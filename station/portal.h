#pragma once
#include "config.h"

// previous is null for a new station; otherwise its values prefill the form.
void startPortal(const StationConfig* previous, const String& problem);
void handlePortal();
