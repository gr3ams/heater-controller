#include "App.h"
#include <string.h>

static byte degreeChar[8] = {
  0b00110, 0b01001, 0b01001, 0b00110,
  0b00000, 0b00000, 0b00000, 0b00000
};
static byte kissChar[8] = {
  B00100, B01010, B01110, B01010,
  B01110, B10001, B11111, B01110
};
static byte heartChar[8] = {
  B00100, B00100, B01110, B01110,
  B11111, B11111, B11111, B01110
};
static byte heatChar[8] = {
  B00000, B00000, B10101, B01010,
  B00000, B10101, B01010, B00000
};
static byte fanFrameA[8] = {
  B00000, B00000, B01000, B01011,
  B00100, B11010, B00010, B00000
};
static byte fanFrameB[8] = {
  B00000, B00000, B00010, B11010,
  B00100, B01011, B01000, B00000
};
static byte dividerChar[8] = {
  B00100, B00100, B00100, B00100,
  B00100, B00100, B00100, B00100
};
static byte oldKissChar[8] = {
  B01110, B10001, B00001, B00010,
  B00010, B00001, B10001, B01110
};
static byte oldGlassChar[8] = {
  B00001, B00010, B00100, B01000,
  B01000, B00100, B00010, B00001
};

static bool fanWasHeating = false;
static byte activeFanFrame = 0;
static uint32_t lastFanFrameAt = 0;

static void updateFanAnimation() {
  if (!heating) {
    if (fanWasHeating) {
      lcd.createChar(1, fanFrameA);
      fanWasHeating = false;
    }
    return;
  }

  if (!fanWasHeating) {
    fanWasHeating = true;
    activeFanFrame = 0;
    lastFanFrameAt = millis();
    lcd.createChar(1, fanFrameA);
    return;
  }

  if (millis() - lastFanFrameAt >= 400) {
    activeFanFrame ^= 1;
    lastFanFrameAt = millis();
    lcd.createChar(1, activeFanFrame ? fanFrameB : fanFrameA);
  }
}

void configureDisplay() {
  lcd.init();
  lcd.backlight();
}

void showStartupScreen() {
  lcd.clear();
  lcd.setCursor(3, 0);
  lcd.print("+[GREAMS]+");
  lcd.setCursor(0, 1);
  lcd.print("+-----v2.4-----+");

  tone(BUZ, 400);
  delay(150);
  noTone(BUZ);
  delay(90);

  tone(BUZ, 400);
  delay(150);
  noTone(BUZ);
  delay(40);

  tone(BUZ, 600);
  delay(255);
  noTone(BUZ);
  delay(2000);

  lcd.clear();
  configureInterfaceGlyphs();
}

void configureInterfaceGlyphs() {
  lcd.createChar(0, heartChar);
  lcd.createChar(1, fanFrameA);
  lcd.createChar(2, heatChar);
  lcd.createChar(3, dividerChar);
  lcd.createChar(4, degreeChar);
  lcd.createChar(5, kissChar);
  lcd.createChar(6, oldKissChar);
  lcd.createChar(7, oldGlassChar);
}

void updateDisplay() {
  updateFanAnimation();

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

void printPadded(int value, byte width) {
  char text[8];
  snprintf(text, sizeof(text), "%d", value);
  byte length = strlen(text);
  while (length++ < width) lcd.print(' ');
  lcd.print(text);
}
