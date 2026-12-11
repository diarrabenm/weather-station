// Same order as LED_PINS in station/leds.cpp, so a LED lighting out of turn is a wiring mistake.
static const uint8_t LED_PINS[6] = {16, 17, 18, 19, 21, 22};
static const char* const LED_NAMES[6] = {"temperature blue", "temperature green", "temperature red",
                                         "humidity blue",    "humidity green",    "humidity red"};
static const uint8_t BUTTON_PIN = 4;
static const unsigned long STEP_MS = 1000;

static uint8_t currentLed = 0;
static unsigned long stepStart = 0;
static bool lastPressed = false;

static void lightOnly(uint8_t index) {
  for (uint8_t i = 0; i < 6; i++) {
    digitalWrite(LED_PINS[i], i == index ? HIGH : LOW);
  }
  Serial.printf("LED %u, GPIO %u: %s\n", index + 1, LED_PINS[index], LED_NAMES[index]);
}

void setup() {
  Serial.begin(115200);
  // The ESP32 boots faster than the serial monitor reconnects
  delay(1000);

  for (uint8_t pin : LED_PINS) {
    pinMode(pin, OUTPUT);
  }
  // Wired between the pin and GND, as in station/button.cpp.
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  lightOnly(currentLed);
  stepStart = millis();
}

void loop() {
  unsigned long now = millis();
  if (now - stepStart >= STEP_MS) {
    stepStart = now;
    currentLed = (currentLed + 1) % 6;
    lightOnly(currentLed);
  }

  // No debounce on purpose: a loose contact shows up as a burst of lines.
  bool pressed = digitalRead(BUTTON_PIN) == LOW;
  if (pressed != lastPressed) {
    lastPressed = pressed;
    Serial.println(pressed ? "Button pressed" : "Button released");
  }
}
