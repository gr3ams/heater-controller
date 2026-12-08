// Heater Controller v1.5
// Description: Refactored climate controller with timed sensor polling and filtering.
// Creator: GREAMS
// License: MIT; see the repository LICENSE file.

#include <Arduino.h>
#include <Wire.h>
#include <string.h>
#include <TroykaDHT.h>
#include <LiquidCrystal_I2C.h>
#include <EncButton.h>

#define RELE 5
#define CLK 10
#define DT 11
#define SW 12
#define BUZ 6
#define DHT_PIN 4

// Режимы входов оставлены такими же, как в рабочем варианте пользователя.
EncButton encoder(CLK, DT, SW);
DHT dht(DHT_PIN, DHT11);
LiquidCrystal_I2C lcd(0x27, 16, 2);

int temperature = 0;
int humidity = 0;
int targetTemperature = 20;
int settingTemperature = 20;
int temperatureSamples[3] = {0, 0, 0};
byte nextTemperatureSample = 0;
bool hasTemperatureReading = false;
bool sensorError = false;
bool settingMode = false;
bool heating = false;
uint32_t lastSensorRead = 0;
uint32_t lastInteraction = 0;

enum DisplayMode { DISPLAY_NONE, DISPLAY_MAIN, DISPLAY_SETTING, DISPLAY_ERROR };
DisplayMode displayedMode = DISPLAY_NONE;
int shownHumidity = -1;
int shownTemperature = -1;
int shownTargetTemperature = -1;
int shownSettingTemperature = -1;
int shownHeating = -1;

byte degreeChar[8] = {
  0b00111, 0b00101, 0b00111, 0b00000,
  0b00000, 0b00000, 0b00000, 0b00000
};
byte kissChar[8] = {
  0b01110, 0b10001, 0b00001, 0b00010,
  0b00010, 0b00001, 0b10001, 0b01110
};
byte glassChar[8] = {
  0b00001, 0b00010, 0b00100, 0b01000,
  0b01000, 0b00100, 0b00010, 0b00001
};
byte heartChar[8] = {
  0b01010, 0b10101, 0b10001, 0b01010,
  0b00100, 0b00000, 0b00000, 0b00000
};
byte mrChar[8] = {
  0b00000, 0b00000, 0b11011, 0b10101,
  0b10101, 0b10001, 0b10001, 0b00000
};
byte prChar[8] = {
  0b00000, 0b00000, 0b11111, 0b10001,
  0b10001, 0b10001, 0b10001, 0b00000
};
byte rrChar[8] = {
  0b00000, 0b00000, 0b11110, 0b10001,
  0b11110, 0b10000, 0b10000, 0b10000
};
byte colonChar[8] = {
  0b00000, 0b00000, 0b11000, 0b11000,
  0b00000, 0b11000, 0b11000, 0b00000
};

void setup() {
  Serial.begin(115200);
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
  processEncoder();
  readSensorWhenDue();
  updateHeater();
  updateDisplay();
  saveTemperatureWhenIdle();
}

void configureEncoder() {
  encoder.setBtnLevel(LOW);
  encoder.setClickTimeout(250);
  encoder.setDebTimeout(30);
  encoder.setEncReverse(false);
  encoder.setEncType(EB_STEP4_LOW);
  encoder.setFastTimeout(30);
}

void configureDisplay() {
  lcd.init();
  lcd.backlight();
  lcd.createChar(0, degreeChar);
  lcd.createChar(1, kissChar);
  lcd.createChar(2, glassChar);
  lcd.createChar(3, heartChar);
  lcd.createChar(4, mrChar);
  lcd.createChar(5, prChar);
  lcd.createChar(6, rrChar);
  lcd.createChar(7, colonChar);
}

void showStartupScreen() {
  lcd.clear();
  tone(BUZ, 2500, 400);
  lcd.setCursor(1, 0);
  lcd.print("Made by Greams");
  lcd.setCursor(12, 1);
  lcd.print("2021");
  delay(1500);
  lcd.clear();
}

void processEncoder() {
  if (encoder.click() && !sensorError && !settingMode) {
    settingMode = true;
    settingTemperature = targetTemperature;
    lastInteraction = millis();
    tone(BUZ, 2500, 100);
  }

  // Читаем общий поворот: это надёжнее раздельных right()/left() событий.
  if (settingMode && !sensorError && encoder.turn()) {
    int step = encoder.pressing() ? 5 : 1;
    settingTemperature += encoder.dir() * step;
    lastInteraction = millis();
  }
}

void readSensorWhenDue() {
  if (settingMode || millis() - lastSensorRead < 2000) return;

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

    temperature = getMedianTemperature();
    humidity = dht.getHumidity();
    sensorError = false;
  } else {
    sensorError = true;
  }
}

void updateHeater() {
  if (sensorError || !hasTemperatureReading) {
    heating = false;
  } else if (!heating && temperature < targetTemperature) {
    // Включаем нагрев, когда температура хотя бы на 1 °C ниже уставки.
    heating = true;
  } else if (heating && temperature >= targetTemperature) {
    // Выключаем нагрев при достижении заданной температуры.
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

void updateDisplay() {
  DisplayMode mode = settingMode ? DISPLAY_SETTING :
                     sensorError ? DISPLAY_ERROR : DISPLAY_MAIN;
  bool redraw = mode != displayedMode;

  if (redraw) {
    lcd.clear();
    displayedMode = mode;
    shownHumidity = -1;
    shownTemperature = -1;
    shownTargetTemperature = -1;
    shownSettingTemperature = -1;
    shownHeating = -1;
  }

  if (mode == DISPLAY_SETTING) showSettingScreen(redraw);
  else if (mode == DISPLAY_ERROR) showSensorError(redraw);
  else showMainScreen(redraw);
}

void showMainScreen(bool redraw) {
  if (redraw) {
    lcd.setCursor(0, 0);
    lcd.write(byte(2));
    lcd.write(byte(1));
    lcd.setCursor(8, 0);
    lcd.print('%');
    lcd.setCursor(10, 0);
    lcd.print("S:");
    lcd.setCursor(14, 0);
    lcd.write(byte(0));
    lcd.print('C');
    lcd.setCursor(0, 1);
    lcd.print("Heat:");
    lcd.setCursor(10, 1);
    lcd.print("N:");
    lcd.setCursor(14, 1);
    lcd.write(byte(0));
    lcd.print('C');
  }

  if (redraw || humidity != shownHumidity) {
    lcd.setCursor(6, 0);
    printPadded(humidity, 2);
    shownHumidity = humidity;
  }
  if (redraw || targetTemperature != shownTargetTemperature) {
    lcd.setCursor(12, 0);
    printPadded(targetTemperature, 2);
    shownTargetTemperature = targetTemperature;
  }
  if (redraw || heating != (shownHeating == 1)) {
    lcd.setCursor(5, 1);
    lcd.print(heating ? "ON " : "OFF");
    shownHeating = heating ? 1 : 0;
  }
  if (redraw || temperature != shownTemperature) {
    lcd.setCursor(12, 1);
    printPadded(temperature, 2);
    shownTemperature = temperature;
  }
}

void showSettingScreen(bool redraw) {
  if (redraw) {
    lcd.setCursor(0, 0);
    lcd.print("Set temperature:");
    lcd.setCursor(14, 1);
    lcd.write(byte(0));
    lcd.print('C');
  }
  if (redraw || settingTemperature != shownSettingTemperature) {
    lcd.setCursor(6, 1);
    printPadded(settingTemperature, 3);
    shownSettingTemperature = settingTemperature;
  }
}

void showSensorError(bool redraw) {
  if (!redraw) return;
  lcd.setCursor(0, 0);
  lcd.print("Sensor error    ");
  lcd.setCursor(0, 1);
  lcd.print("Check sensor!   ");
}

void saveTemperatureWhenIdle() {
  if (!settingMode || millis() - lastInteraction < 5000) return;

  targetTemperature = settingTemperature;
  settingMode = false;
  tone(BUZ, 2500, 80);
}

void printPadded(int value, byte width) {
  char text[8];
  snprintf(text, sizeof(text), "%d", value);
  byte length = strlen(text);
  while (length++ < width) lcd.print(' ');
  lcd.print(text);
}
