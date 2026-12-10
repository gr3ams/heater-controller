#include "App.h"

void readSensorWhenDue() {
  if (settingMode || settingsMenuMode || millis() - lastSensorRead < 2000) return;

  lastSensorRead = millis();
  dht.read();

  if (dht.getState() == DHT_OK) {
    int newTemperature = dht.getTemperatureC();
    bool restartFilter = !hasTemperatureReading || sensorError;

    if (restartFilter) {
      temperatureSamples[0] = newTemperature;
      temperatureSamples[1] = newTemperature;
      temperatureSamples[2] = newTemperature;
      nextTemperatureSample = 0;
      hasTemperatureReading = true;
    } else {
      temperatureSamples[nextTemperatureSample] = newTemperature;
      nextTemperatureSample = (nextTemperatureSample + 1) % 3;
    }

    rawTemperature = getMedianTemperature();
    temperature = rawTemperature + sensorOffset;
    humidity = dht.getHumidity();
    sensorError = false;
  } else {
    sensorError = true;
  }
}

void updateHeater() {
  if (sensorError || !hasTemperatureReading) {
    heating = false;
  } else if (!heating && temperature <= targetTemperature - hysteresis) {
    heating = true;
  } else if (heating && temperature >= targetTemperature) {
    heating = false;
  }
  digitalWrite(RELE, heating ? HIGH : LOW);
}

int getMedianTemperature() {
  int a = temperatureSamples[0];
  int b = temperatureSamples[1];
  int c = temperatureSamples[2];

  if (a > b) { int swap = a; a = b; b = swap; }
  if (b > c) { int swap = b; b = c; c = swap; }
  if (a > b) { int swap = a; a = b; b = swap; }
  return b;
}
