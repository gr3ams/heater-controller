// Heater Controller v1.0
// Description: DHT11 temperature and humidity monitor with a 16x2 I2C display.
// Creator: GREAMS
// License: MIT; see the repository LICENSE file.

#include <Wire.h>
#include <TroykaDHT.h>
#include <LiquidCrystal_I2C.h>
// передаём номер пина к которому подключён датчик и тип датчика
// типы сенсоров: DHT11, DHT21, DHT22
#define rele 6
DHT dht(4, DHT11);
LiquidCrystal_I2C lcd(0x27, 16, 2);

int temp_state = 0;
int rele_state = 0;

byte degree[8] = // кодируем символ градуса
{
  B00111,
  B00101,
  B00111,
  B00000,
  B00000,
  B00000,
  B00000,
};
byte kiss[8] = {
  0b01110,
  0b10001,
  0b00001,
  0b00010,
  0b00010,
  0b00001,
  0b10001,
  0b01110
};
byte glass[8] = {
  0b00010,
  0b00100,
  0b01000,
  0b10000,
  0b10000,
  0b01000,
  0b00100,
  0b00010
};

void setup() {
  Serial.begin(9600);
  dht.begin();
  lcd.init();
  lcd.backlight();
  lcd.createChar(0, degree); // Создаем символ под номером 1
  lcd.createChar(1, kiss);
  lcd.createChar(2, glass);
}

void loop() {

  dht.read(); // считывание данных с датчика

  switch (dht.getState()) { // проверяем состояние данных
    // всё OK
    case DHT_OK:
      // нормальная работа
      lcd.clear();
      Serial.print("Temperature = "); // отрисвока параметров в com порт
      Serial.print(dht.getTemperatureC()); // отрисвока параметров в com порт
      Serial.println(" C \t"); // отрисвока параметров в com порт
      lcd.setCursor(0, 0);
      lcd.print(char(2)); // отрисовка интерфейса
      lcd.setCursor(1, 0);
      lcd.print(char(1)); // отрисовка интерфейса
      lcd.setCursor(10, 0);
      lcd.print(dht.getTemperatureC()); // отрисовка температуры
      lcd.setCursor(14, 0);
      lcd.print(char(0)); // отрисовка символа градуса на дисплей
      lcd.setCursor(15, 0);
      lcd.print("C"); // отрисовка интерфейса

      Serial.print("Humidity = "); // отрисвока параметров в com порт
      Serial.print(dht.getHumidity()); // отрисвока параметров в com порт
      Serial.println(" %"); // отрисвока параметров в com порт
      lcd.setCursor(0, 1);
      lcd.print(""); // отрисовка интерфейса
      lcd.setCursor(13, 1);
      lcd.print(dht.getHumidity()); // отрисовка влажности
      lcd.setCursor(15, 1);
      lcd.print("%"); // отрисовка интерфейса

      /*Serial.print("Temperature = ");
        Serial.print(dht.getTemperatureF());
        Serial.println(" F \t");*/
      break;
    // ошибка контрольной суммы
    case DHT_ERROR_CHECKSUM:
      Serial.println("Checksum error");
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Error:"); // отрисовка интерфейса
      lcd.setCursor(9, 0);
      lcd.print("(x__x)"); // отрисовка интерфейса
      lcd.setCursor(0, 1);
      lcd.print("Checksum error!"); // отрисовка интерфейса
      break;
    // превышение времени ожидания
    case DHT_ERROR_TIMEOUT:
      Serial.println("Time out error");
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Error:"); // отрисовка интерфейса
      lcd.setCursor(9, 0);
      lcd.print("(x__x)"); // отрисовка интерфейса
      lcd.setCursor(0, 1);
      lcd.print("Time out error!"); // отрисовка интерфейса
      break;
    // данных нет, датчик не реагирует или отсутствует
    case DHT_ERROR_NO_REPLY:
      Serial.println("Sensor not connected");
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Error:"); // отрисовка интерфейса
      lcd.setCursor(9, 0);
      lcd.print("(x__x)"); // отрисовка интерфейса
      lcd.setCursor(0, 1);
      lcd.print("Check sensor!"); // отрисовка интерфейса

      break;
  }

  // ждём две секунды
  delay(2000);
}
