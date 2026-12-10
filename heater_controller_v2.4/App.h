#pragma once

#include <Arduino.h>
#include <EncButton.h>
#include <LiquidCrystal_I2C.h>
#include <TroykaDHT.h>

#define RELE 5
#define CLK 10
#define DT 11
#define SW 12
#define BUZ 6
#define DHT_PIN 4

extern EncButton encoder;
extern DHT dht;
extern LiquidCrystal_I2C lcd;

extern int temperature;
extern int rawTemperature;
extern int humidity;
extern int targetTemperature;
extern int settingTemperature;
extern int hysteresis;
extern int sensorOffset;
extern byte uiInterface;
extern int temperatureSamples[3];
extern byte nextTemperatureSample;
extern bool hasTemperatureReading;
extern bool sensorError;
extern bool settingMode;
extern bool settingsMenuMode;
extern bool settingEditMode;
extern bool heating;
extern bool longPressHandled;
extern bool secondBeepPending;
extern byte selectedSetting;
extern byte editSetting;
extern int editValue;
extern uint32_t lastSensorRead;
extern uint32_t lastInteraction;
extern uint32_t buttonPressStarted;
extern uint32_t lastMenuActivity;
extern uint32_t secondBeepAt;

enum DisplayMode {
  DISPLAY_NONE,
  DISPLAY_MAIN,
  DISPLAY_SETTING,
  DISPLAY_SETTINGS_MENU,
  DISPLAY_SETTINGS_EDIT,
  DISPLAY_ERROR
};

extern DisplayMode displayedMode;
extern int shownHumidity;
extern int shownTemperature;
extern int shownTargetTemperature;
extern int shownSettingTemperature;
extern int shownHeating;
extern int shownMenuSelection;
extern int shownEditValue;

void configureEncoder();
void configureDisplay();
void showStartupScreen();
void configureInterfaceGlyphs();
void processEncoder();
void handleButtonHold();
void beginSettingEdit();
void changeEditValue(int direction);
void handleMenuTimeout();
void saveEditedSetting();
void shortBeep();
void confirmationBeep();
void serviceBuzzer();
void loadSettings();
void saveSettings();
void readSensorWhenDue();
void updateHeater();
int getMedianTemperature();
void updateDisplay();
void showSettingsMenu(bool redraw);
void showSettingEditor(bool redraw);
void showMainScreen(bool redraw);
void showNewMainScreen(bool redraw);
void showOldMainScreen(bool redraw);
void showSettingScreen(bool redraw);
void showSensorError(bool redraw);
void saveTemperatureWhenIdle();
void printPadded(int value, byte width);
