#include "App.h"
#include <EEPROM.h>

void configureEncoder() {
  encoder.setBtnLevel(LOW);
  encoder.setClickTimeout(250);
  encoder.setDebTimeout(30);
  encoder.setEncReverse(false);
  encoder.setEncType(EB_STEP4_LOW);
  encoder.setFastTimeout(30);
}

void processEncoder() {
  if (encoder.click() && !sensorError && !settingMode) {
    if (settingsMenuMode && !settingEditMode) {
      beginSettingEdit();
    } else if (!settingsMenuMode) {
      settingMode = true;
      settingTemperature = targetTemperature;
      lastInteraction = millis();
      shortBeep();
    }
  }

  if (!encoder.turn()) return;

  if (settingsMenuMode && !settingEditMode) {
    selectedSetting = (selectedSetting + (encoder.dir() > 0 ? 1 : 3)) % 4;
    lastMenuActivity = millis();
    shortBeep();
  } else if (settingsMenuMode && settingEditMode) {
    changeEditValue(encoder.dir());
    lastMenuActivity = millis();
  } else if (settingMode && !sensorError) {
    int step = encoder.pressing() ? 5 : 1;
    int previousTemperature = settingTemperature;
    settingTemperature += encoder.dir() * step;
    if (settingTemperature < 5) settingTemperature = 5;
    if (settingTemperature > 35) settingTemperature = 35;
    lastInteraction = millis();
    if (settingTemperature != previousTemperature) shortBeep();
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
  shortBeep();
}

void changeEditValue(int direction) {
  int previousValue = editValue;
  editValue += direction;
  if (editSetting == 0) editValue = constrain(editValue, 5, 35);
  else if (editSetting == 1) editValue = constrain(editValue, 1, 5);
  else if (editSetting == 2) editValue = constrain(editValue, -5, 5);
  else editValue = constrain(editValue, 0, 1);
  if (editValue != previousValue) shortBeep();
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
  confirmationBeep();
}

void shortBeep() {
  tone(BUZ, 2500, 45);
}

void confirmationBeep() {
  tone(BUZ, 2500, 55);
  secondBeepAt = millis() + 150;
  secondBeepPending = true;
}

void serviceBuzzer() {
  if (!secondBeepPending || (int32_t)(millis() - secondBeepAt) < 0) return;
  tone(BUZ, 2500, 55);
  secondBeepPending = false;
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

void saveTemperatureWhenIdle() {
  if (!settingMode || millis() - lastInteraction < 5000) return;

  targetTemperature = settingTemperature;
  saveSettings();
  settingMode = false;
  confirmationBeep();
}
