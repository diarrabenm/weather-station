#include <Preferences.h>

Preferences storage;

void setup() {
  Serial.begin(115200);
  // The ESP32 boots faster than the serial monitor reconnects
  delay(1000);

  storage.begin("test", false);
  String saved = storage.getString("message", "");

  if (saved.isEmpty()) {
    Serial.println("Nothing stored, writing a message then restarting");
    storage.putString("message", "Hello from flash memory");
    storage.end();
    ESP.restart();
  }

  Serial.print("Read after restart: ");
  Serial.println(saved);
  Serial.println("Send 'c' to erase the memory and run the test again");
}

void loop() {
  if (Serial.available() && Serial.read() == 'c') {
    storage.clear();
    storage.end();
    Serial.println("Memory erased, restarting");
    ESP.restart();
  }
}
