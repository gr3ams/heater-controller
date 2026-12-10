// Heater Controller v2.4
// Description: Modular climate controller with animated fan and startup melody.
// Creator: GREAMS
// License: MIT; see the repository LICENSE file.

#include "App.h"

void setup() {
  Serial.begin(115200);
  loadSettings();
  configureEncoder();
  configureDisplay();
  dht.begin();

  pinMode(RELE, OUTPUT);
  pinMode(BUZ, OUTPUT);
  digitalWrite(RELE, LOW);
  showStartupScreen();
}

void loop() {
  encoder.tick();
  serviceBuzzer();
  handleButtonHold();
  processEncoder();
  handleMenuTimeout();
  readSensorWhenDue();
  updateHeater();
  updateDisplay();
  saveTemperatureWhenIdle();
}
