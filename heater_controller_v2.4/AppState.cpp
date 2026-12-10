#include "App.h"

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
bool secondBeepPending = false;
byte selectedSetting = 0;
byte editSetting = 0;
int editValue = 0;
uint32_t lastSensorRead = 0;
uint32_t lastInteraction = 0;
uint32_t buttonPressStarted = 0;
uint32_t lastMenuActivity = 0;
uint32_t secondBeepAt = 0;

DisplayMode displayedMode = DISPLAY_NONE;
int shownHumidity = -1;
int shownTemperature = -1;
int shownTargetTemperature = -1;
int shownSettingTemperature = -1;
int shownHeating = -1;
int shownMenuSelection = -1;
int shownEditValue = 32767;
