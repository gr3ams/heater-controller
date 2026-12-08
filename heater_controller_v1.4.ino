// Heater Controller v1.4
// Description: Encoder-controlled target temperature and heater output.
// Creator: GREAMS
// License: MIT; see the repository LICENSE file.

#include <Wire.h>
#include <TroykaDHT.h>
#include <LiquidCrystal_I2C.h>
#include <EncButton.h>

#define rele 5
#define CLK 10
#define DT 11
#define SW 12
#define buz 6

// Старая GyverEncoder включала внутреннюю подтяжку и для каналов энкодера.
// Сохраняем это поведение в EncButton; кнопка замыкает на GND.
EncButton eb(10, 11, 12);
DHT dht(4, DHT11); // типы сенсоров: DHT11, DHT21, DHT22
LiquidCrystal_I2C lcd(0x27, 16, 2);

int temp_state = 0; //sys
int humi_state = 0; //sys
int errore = 0;     //sys

int val = 20; //enc
int nazh = 0;
uint32_t timen = 0;
int set_temp = 20;
int sus = 0;

int rele_state = 0; //sys
int heating = 0;

byte degree[8] = // кодируем символ градуса
{
  0b00111,
  0b00101,
  0b00111,
  0b00000,
  0b00000,
  0b00000,
  0b00000,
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
  0b00001,
  0b00010,
  0b00100,
  0b01000,
  0b01000,
  0b00100,
  0b00010,
  0b00001
};
byte heart[8] = {
  0b01010,
  0b10101,
  0b10001,
  0b01010,
  0b00100,
  0b00000,
  0b00000,
  0b00000
};
byte mr[8] = {
  0b00000,
  0b00000,
  0b11011,
  0b10101,
  0b10101,
  0b10001,
  0b10001,
  0b00000
};
byte pr[8] = {
  0b00000,
  0b00000,
  0b11111,
  0b10001,
  0b10001,
  0b10001,
  0b10001,
  0b00000
};
byte rr[8] = {
  0b00000,
  0b00000,
  0b11110,
  0b10001,
  0b11110,
  0b10000,
  0b10000,
  0b10000
};
byte dvoet[8] = {
  0b00000,
  0b00000,
  0b11000,
  0b11000,
  0b00000,
  0b11000,
  0b11000,
  0b00000
};

unsigned long timing;

void setup() {
  Serial.begin(115200);

  eb.setBtnLevel(LOW);
  eb.setClickTimeout(500);
  eb.setDebTimeout(50);
  eb.setHoldTimeout(600);
  eb.setStepTimeout(200);
  eb.setTimeout(1000);

  eb.setEncReverse(0);
  eb.setEncType(EB_STEP4_LOW);
  eb.setFastTimeout(30);
  eb.counter = 0;

  dht.begin();

  lcd.init();
  lcd.backlight();
  lcd.createChar(0, degree); // Создаем символ под номером 1
  lcd.createChar(1, kiss);
  lcd.createChar(2, glass);
  lcd.createChar(3, heart);
  lcd.createChar(4, mr);
  lcd.createChar(5, pr);
  lcd.createChar(6, rr);
  lcd.createChar(7, dvoet);

  pinMode(rele, OUTPUT);
  pinMode(buz, OUTPUT);

  lcd.clear();
  tone(buz, 2500, 400);
  lcd.setCursor(1, 0);
  lcd.print("Made by Greams");
  lcd.setCursor(12, 1);
  lcd.print("2021");
  delay(2500);
}

void loop() {

  
  if (millis() - timing > 2000 and nazh == 0) {
    dht.read();
    switch (dht.getState()) { // проверяем состояние данных
      // всё OK
      case DHT_OK:
        // нормальная работа
        temp_state = dht.getTemperatureC();
        humi_state = dht.getHumidity();
        errore = 0;
        lcd.clear();
        break;
      // ошибка контрольной суммы
      case DHT_ERROR_CHECKSUM:

        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Error:"); // отрисовка интерфейса
        lcd.setCursor(9, 0);
        lcd.print("(x__x)"); // отрисовка интерфейса
        lcd.setCursor(0, 1);
        lcd.print("Checksum error!"); // отрисовка интерфейса
        errore = 1;
        break;
      // превышение времени ожидания
      case DHT_ERROR_TIMEOUT:

        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Error:"); // отрисовка интерфейса
        lcd.setCursor(9, 0);
        lcd.print("(x__x)"); // отрисовка интерфейса
        lcd.setCursor(0, 1);
        lcd.print("Time out error!"); // отрисовка интерфейса
        errore = 1;
        break;
      // данных нет, датчик не реагирует или отсутствует
      case DHT_ERROR_NO_REPLY:

        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Error:"); // отрисовка интерфейса
        lcd.setCursor(9, 0);
        lcd.print("(x__x)"); // отрисовка интерфейса
        lcd.setCursor(0, 1);
        lcd.print("Check sensor!"); // отрисовка интерфейса
        errore = 1;
        break;
    }
    timing = millis();

  }


  if (errore == 0 and nazh == 0) {
    lcd.setCursor(0, 0);
    lcd.print(char(2)); // отрисовка интерфейса
    lcd.setCursor(1, 0);
    lcd.print(char(1)); // отрисовка интерфейса

    lcd.setCursor(10, 1);
    lcd.print("N:");
    lcd.setCursor(14, 1);
    lcd.print(char(0)); // отрисовка символа градуса на дисплей
    lcd.setCursor(15, 1);
    lcd.print("C"); // отрисовка интерфейса
    lcd.setCursor(12, 1);
    lcd.print(temp_state);

    lcd.setCursor(10, 0);
    lcd.print("S:");
    lcd.setCursor(14, 0);
    lcd.print(char(0)); // отрисовка символа градуса на дисплей
    lcd.setCursor(15, 0);
    lcd.print("C"); // отрисовка интерфейса
    lcd.setCursor(12, 0);
    lcd.print(set_temp);

    lcd.setCursor(6, 0);
    lcd.print(humi_state); // отрисовка влажности
    lcd.setCursor(8, 0);
    lcd.print("%"); // отрисовка интерфейса

    lcd.setCursor(0, 1);
    lcd.print("Heat:");
    if (heating == 1) {
      lcd.setCursor(5, 1);
      lcd.print("ON");
    }
    else {
      lcd.setCursor(5, 1);
      lcd.print("OFF");
    }
  }

  eb.tick();
  

  if (eb.click() and errore == 0 and nazh == 0) nazh = 1;

  if (nazh == 1 and errore == 0) {
    if (eb.right()) val++;
    if (eb.left()) val--;
    if (eb.rightH()) val += 5;
    if (eb.leftH()) val -= 5;
    if (sus == 0) {
      timen = millis();
      sus = 1;
      lcd.clear();
      tone(buz, 2500, 150);
    }
    lcd.setCursor(0, 0);
    lcd.print("Set temperature:"); // отрисовка интерфейса
    lcd.setCursor(8, 1);
    lcd.print(char(0)); // отрисовка символа градуса на дисплей
    lcd.setCursor(9, 1);
    lcd.print("C");
    lcd.setCursor(6, 1);
    lcd.print(val);

    if (millis() >= timen + 5000) {
      nazh = 0;
      sus = 0;
      delay(10);
      timen = 0;
      set_temp = val;
      tone(buz, 2500, 50);
      delay(100);
      tone(buz, 2500, 50);
    }
  }

  if (temp_state + 1 < set_temp) {
    digitalWrite(rele, HIGH);
    heating = 1;
  }
  else {
    digitalWrite(rele, LOW);
    heating = 0;
  }

  Serial.println(nazh);
}
