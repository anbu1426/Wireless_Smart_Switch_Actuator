#include <Preferences.h>
Preferences prefs;

void setup() {
  Serial.begin(115200);
  prefs.begin("pumpsmart", false);
  prefs.clear();
  prefs.end();
  Serial.println("Credentials cleared!");
}

void loop() {}
