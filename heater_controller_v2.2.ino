// Heater Controller v2.2
// Description: Selectable NEW and OLD main-screen layouts.
// Creator: GREAMS
// License: MIT; see the repository LICENSE file.

#include <Arduino.h>
#include <Wire.h>
#include <string.h>
#include <EEPROM.h>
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
int rawTemperature = 0;
int humidity = 0;
int targetTemperature = 20;
int settingTemperature = 20;
int hysteresis = 1;
int sensorOffset = 0;
byte uiInterface = 0;  // 0 = NEW, 1 = OLD
int temperatureSamples[3] = {0, 0, 0};
byte nextTemperatureSample = 0;
bool hasTemperatureReading = false;
bool sensorError = false;
bool settingMode = false;
bool settingsMenuMode = false;
bool settingEditMode = false;
bool heating = false;
bool longPressHandled = false;
byte selectedSetting = 0;
byte editSetting = 0;
int editValue = 0;
uint32_t lastSensorRead = 0;
uint32_t lastInteraction = 0;
uint32_t buttonPressStarted = 0;
uint32_t lastMenuActivity = 0;

enum DisplayMode {
  DISPLAY_NONE,
  DISPLAY_MAIN,
  DISPLAY_SETTING,
  DISPLAY_SETTINGS_MENU,
  DISPLAY_SETTINGS_EDIT,
  DISPLAY_ERROR
};
DisplayMode displayedMode = DISPLAY_NONE;
int shownHumidity = -1;
int shownTemperature = -1;
int shownTargetTemperature = -1;
int shownSettingTemperature = -1;
int shownHeating = -1;
int shownMenuSelection = -1;
int shownEditValue = 32767;

byte degreeChar[8] = {
  0b00110, 0b01001, 0b01001, 0b00110,
  0b00000, 0b00000, 0b00000, 0b00000
};
byte kissChar[8] = {
  B00100, B01010, B01110, B01010,
  B01110, B10001, B11111, B01110
};
byte glassChar[8] = {
  0b00100, 0b00100, 0b01010, 0b01010,
  0b01110, 0b11111, 0b11111, 0b01110
};
byte heartChar[8] = {
  B00100, B00100, B01110, B01110,
  B11111, B11111, B11111, B01110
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
byte targetChar[8] = {
  0b00100, 0b01110, 0b11111, 0b10101,
  0b11111, 0b01110, 0b00100, 0b00000
};
byte heatChar[8] = {
  B00000, B00000, B10101, B01010,
  B00000, B10101, B01010, B00000
};
byte fanChar[8] = {
  B11111, B11111, B11111, B11111,
  B11111, B11111, B11111, B11111
};
byte dividerChar[8] = {
  B00100, B00100, B00100, B00100,
  B00100, B00100, B00100, B00100
};
byte oldKissChar[8] = {
  B01110, B10001, B00001, B00010,
  B00010, B00001, B10001, B01110
};
byte oldGlassChar[8] = {
  B00001, B00010, B00100, B01000,
  B01000, B00100, B00010, B00001
};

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
  handleButtonHold();
  processEncoder();
  handleMenuTimeout();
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
}

void showStartupScreen() {
  lcd.clear();
  tone(BUZ, 2500, 400);
  lcd.setCursor(3, 0);
  lcd.print("+[GREAMS]+");
  lcd.setCursor(0, 1);
  lcd.print("+-----v2.2-----+");
  delay(1800);
  lcd.clear();
  configureInterfaceGlyphs();
}

void configureInterfaceGlyphs() {
  // CGRAM: new UI uses 0-5; old UI also uses 6-7 for its original icons.
  lcd.createChar(0, heartChar);
  lcd.createChar(1, fanChar);
  lcd.createChar(2, heatChar);
  lcd.createChar(3, dividerChar);
  lcd.createChar(4, degreeChar);
  lcd.createChar(5, kissChar);
  lcd.createChar(6, oldKissChar);
  lcd.createChar(7, oldGlassChar);
}

void processEncoder() {
  if (encoder.click() && !sensorError && !settingMode) {
    if (settingsMenuMode && !settingEditMode) {
      beginSettingEdit();
    } else if (!settingsMenuMode) {
      settingMode = true;
      settingTemperature = targetTemperature;
      lastInteraction = millis();
      tone(BUZ, 2500, 100);
    }
  }

  if (!encoder.turn()) return;

  if (settingsMenuMode && !settingEditMode) {
    selectedSetting = (selectedSetting + (encoder.dir() > 0 ? 1 : 3)) % 4;
    lastMenuActivity = millis();
  } else if (settingsMenuMode && settingEditMode) {
    changeEditValue(encoder.dir());
    lastMenuActivity = millis();
  } else if (settingMode && !sensorError) {
    int step = encoder.pressing() ? 5 : 1;
    settingTemperature += encoder.dir() * step;
    if (settingTemperature < 5) settingTemperature = 5;
    if (settingTemperature > 35) settingTemperature = 35;
    lastInteraction = millis();
  }
}

void handleButtonHold() {
  if (encoder.press()) {
    buttonPressStarted = millis();
    longPressHandled = false;
  }

  if (longPressHandled || !encoder.pressing()) return;

  uint32_t heldFor = millis() - buttonPressStarted;
  if (!settingsMenuMode && !settingMode && heldFor >= 1000) {
    settingsMenuMode = true;
    settingEditMode = false;
    selectedSetting = 0;
    lastMenuActivity = millis();
    longPressHandled = true;
    tone(BUZ, 2500, 150);
  }
}

void beginSettingEdit() {
  editSetting = selectedSetting;
  if (editSetting == 0) editValue = targetTemperature;
  else if (editSetting == 1) editValue = hysteresis;
  else if (editSetting == 2) editValue = sensorOffset;
  else editValue = uiInterface;
  settingEditMode = true;
  lastMenuActivity = millis();
  tone(BUZ, 2500, 100);
}

void changeEditValue(int direction) {
  editValue += direction;
  if (editSetting == 0) editValue = constrain(editValue, 5, 35);
  else if (editSetting == 1) editValue = constrain(editValue, 1, 5);
  else if (editSetting == 2) editValue = constrain(editValue, -5, 5);
  else editValue = constrain(editValue, 0, 1);
}

void handleMenuTimeout() {
  if (!settingsMenuMode || millis() - lastMenuActivity < 3000) return;

  if (settingEditMode) saveEditedSetting();
  settingsMenuMode = false;
  settingEditMode = false;
}

void saveEditedSetting() {
  if (editSetting == 0) targetTemperature = editValue;
  else if (editSetting == 1) hysteresis = editValue;
  else if (editSetting == 2) {
    sensorOffset = editValue;
    temperature = rawTemperature + sensorOffset;
  } else uiInterface = editValue;
  saveSettings();
}

void loadSettings() {
  byte storedTarget = EEPROM.read(0);
  byte storedHysteresis = EEPROM.read(1);
  byte storedOffset = EEPROM.read(2);
  byte storedInterface = EEPROM.read(3);

  if (storedTarget >= 5 && storedTarget <= 35) targetTemperature = storedTarget;
  if (storedHysteresis >= 1 && storedHysteresis <= 5) hysteresis = storedHysteresis;
  if (storedOffset <= 10) sensorOffset = (int)storedOffset - 5;
  if (storedInterface <= 1) uiInterface = storedInterface;
}

void saveSettings() {
  EEPROM.update(0, (byte)targetTemperature);
  EEPROM.update(1, (byte)hysteresis);
  EEPROM.update(2, (byte)(sensorOffset + 5));
  EEPROM.update(3, uiInterface);
}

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
    // Включаем нагрев ниже уставки с выбранным гистерезисом.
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
  DisplayMode mode = settingsMenuMode
                         ? (settingEditMode ? DISPLAY_SETTINGS_EDIT : DISPLAY_SETTINGS_MENU)
                         : settingMode ? DISPLAY_SETTING
                         : sensorError ? DISPLAY_ERROR : DISPLAY_MAIN;
  bool redraw = mode != displayedMode;

  if (redraw) {
    lcd.clear();
    displayedMode = mode;
    shownHumidity = -1;
    shownTemperature = -1;
    shownTargetTemperature = -1;
    shownSettingTemperature = -1;
    shownHeating = -1;
    shownMenuSelection = -1;
    shownEditValue = 32767;
  }

  if (mode == DISPLAY_SETTING) showSettingScreen(redraw);
  else if (mode == DISPLAY_SETTINGS_MENU) showSettingsMenu(redraw);
  else if (mode == DISPLAY_SETTINGS_EDIT) showSettingEditor(redraw);
  else if (mode == DISPLAY_ERROR) showSensorError(redraw);
  else showMainScreen(redraw);
}

void showSettingsMenu(bool redraw) {
  if (redraw) {
    lcd.setCursor(0, 0);
    lcd.print("Settings:");
  }

  if (redraw || selectedSetting != shownMenuSelection) {
    const char* labels[] = {"Target temp", "Hysteresis", "Sensor offset", "Interface"};
    lcd.setCursor(0, 1);
    lcd.print("> ");
    lcd.print(labels[selectedSetting]);
    byte used = 2 + strlen(labels[selectedSetting]);
    while (used++ < 16) lcd.print(' ');
    shownMenuSelection = selectedSetting;
  }
}

void showSettingEditor(bool redraw) {
  if (redraw) {
    const char* labels[] = {"Target temp:", "Hysteresis:", "Sensor offset:", "Interface:"};
    lcd.setCursor(0, 0);
    lcd.print(labels[editSetting]);
  }

  if (redraw || editValue != shownEditValue) {
    lcd.setCursor(0, 1);
    if (editSetting == 3) {
      lcd.print("Value: ");
      lcd.print(editValue == 0 ? "NEW" : "OLD");
      lcd.print("        ");
    } else {
      lcd.print("Value: ");
      if (editSetting == 2 && editValue >= 0) lcd.print('+');
      lcd.print(editValue);
      lcd.write(byte(4));
      lcd.print('C');
      lcd.print("   ");
    }
    shownEditValue = editValue;
  }
}

void showMainScreen(bool redraw) {
  if (uiInterface == 0) showNewMainScreen(redraw);
  else showOldMainScreen(redraw);
}

void showNewMainScreen(bool redraw) {
  if (redraw) {
    lcd.setCursor(0, 0);
    lcd.write(byte(0));
    lcd.print(':');
    lcd.setCursor(4, 0);
    lcd.print('%');
    lcd.setCursor(6, 0);
    lcd.write(byte(3));
    lcd.setCursor(7, 0);
    lcd.print("SET");
    lcd.setCursor(10, 0);
    lcd.write(byte(5));
    lcd.setCursor(11, 0);
    lcd.print(':');
    lcd.setCursor(14, 0);
    lcd.write(byte(4));
    lcd.print('C');
    lcd.setCursor(0, 1);
    lcd.write(byte(1));
    lcd.setCursor(1, 1);
    lcd.write(byte(2));
    lcd.setCursor(2, 1);
    lcd.print(':');
    lcd.setCursor(3, 1);
    lcd.print("OFF");
    lcd.setCursor(6, 1);
    lcd.write(byte(3));
    lcd.setCursor(7, 1);
    lcd.print("CUR");
    lcd.setCursor(10, 1);
    lcd.write(byte(5));
    lcd.setCursor(11, 1);
    lcd.print(':');
    lcd.setCursor(14, 1);
    lcd.write(byte(4));
    lcd.print('C');
  }

  if (redraw || humidity != shownHumidity) {
    lcd.setCursor(2, 0);
    printPadded(humidity, 2);
    shownHumidity = humidity;
  }
  if (redraw || targetTemperature != shownTargetTemperature) {
    lcd.setCursor(12, 0);
    printPadded(targetTemperature, 2);
    shownTargetTemperature = targetTemperature;
  }
  if (redraw || heating != (shownHeating == 1)) {
    lcd.setCursor(3, 1);
    lcd.print(heating ? "ON " : "OFF");
    shownHeating = heating ? 1 : 0;
  }
  if (redraw || temperature != shownTemperature) {
    lcd.setCursor(12, 1);
    printPadded(temperature, 2);
    shownTemperature = temperature;
  }
}

void showOldMainScreen(bool redraw) {
  if (redraw) {
    lcd.setCursor(0, 0);
    lcd.write(byte(7));
    lcd.write(byte(6));
    lcd.setCursor(8, 0);
    lcd.print('%');
    lcd.setCursor(10, 0);
    lcd.print("S:");
    lcd.setCursor(14, 0);
    lcd.write(byte(4));
    lcd.print('C');

    lcd.setCursor(0, 1);
    lcd.print("Heat:");
    lcd.setCursor(10, 1);
    lcd.print("N:");
    lcd.setCursor(14, 1);
    lcd.write(byte(4));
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
    lcd.setCursor(8, 1);
    lcd.write(byte(4));
    lcd.print('C');
  }
  if (redraw || settingTemperature != shownSettingTemperature) {
    lcd.setCursor(6, 1);
    printPadded(settingTemperature, 2);
    shownSettingTemperature = settingTemperature;
  }
}

void showSensorError(bool redraw) {
  if (!redraw) return;
  lcd.setCursor(0, 0);
  lcd.print("SENSOR ERROR    ");
  lcd.setCursor(0, 1);
  lcd.print("Check DHT11     ");
}

void saveTemperatureWhenIdle() {
  if (!settingMode || millis() - lastInteraction < 5000) return;

  targetTemperature = settingTemperature;
  saveSettings();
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
