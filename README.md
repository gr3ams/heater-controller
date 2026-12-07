# Heater Controller

<p align="center">
  <a href="#english">🇬🇧 English</a> ·
  <a href="#russian">🇷🇺 Русский</a>
</p>

Arduino thermostat and room climate display for a workshop. It reads temperature and humidity from a DHT11, shows the readings on a 16×2 I²C LCD, and controls a heater output using a rotary encoder.

> **Current release: v2.4** — a modular sketch with configurable temperature, hysteresis, sensor offset, selectable display layout, and an animated fan icon.

> **Safety:** This is an experimental hobby project, not a certified heater controller or safety device. See [SAFETY.md](SAFETY.md) before building, testing, or sharing it.

## Releases

| Version | Notes |
| --- | --- |
| [v1.0](heater_controller_v1.0/) | Initial temperature and humidity display |
| [v1.4](heater_controller_v1.4/) | Rotary encoder, target temperature, and heater control |
| [v1.5](heater_controller_v1.5/) | Refactored control loop and filtered sensor readings |
| [v1.6](heater_controller_v1.6/) | Updated display graphics and temperature selection limits |
| [v2.1](heater_controller_v2.1/) | Settings menu, hysteresis, and sensor offset |
| [v2.2](heater_controller_v2.2/) | NEW/OLD display selection and versioned startup screen |
| [v2.3](heater_controller_v2.3/) | Modular source files and interface sounds |
| [v2.4](heater_controller_v2.4/) | Animated fan icon and startup melody |

Each release folder contains its own `CHANGELOG.md`. The low-voltage component diagram is shown below. The mains-wiring image is excluded from the public README and ignored by Git because it is not a verified installation design.

## v2.4 overview

- **Temperature:** DHT11 readings are collected every two seconds. A median of the latest three samples smooths short jumps.
- **Humidity:** displayed as an integer percentage.
- **Heater control:** turns on at or below `target − hysteresis` and turns off at the target. Sensor errors force the output off.
- **Display:** 16×2 LCD with NEW and OLD layouts. The NEW layout uses custom characters for humidity, fan, heat, degree, and temperature labels.
- **Fan animation:** two frames switch every 400 ms while heating is active. When heating is off, the fan stays on frame A and the heat icon remains visible beside `OFF`.
- **Startup:** shows the GREAMS title and v2.4 while playing two short 400 Hz tones followed by a 600 Hz tone.
- **Settings storage:** saved values are kept in the Uno's EEPROM and loaded after restart.

## Controls and settings

| Control / setting | Operation | Range / behavior |
| --- | --- | --- |
| Quick target adjustment | Click the encoder on the main screen, then rotate. Hold the encoder while rotating for larger steps. | 1 °C per step, or 5 °C while held; target is limited to 5–35 °C. Saves after 5 seconds without input. |
| Open Settings | Hold the encoder button on the main screen. | Opens after 1 second. |
| Settings carousel | Rotate to browse; click to open the highlighted item. | Target temperature, Hysteresis, Sensor offset, Interface. Returns to the main screen after 3 seconds idle. |
| Target temperature | Rotate in the item editor. | 5–35 °C. |
| Hysteresis | Rotate in the item editor. | 1–5 °C. Heating turns on at `target − hysteresis` and turns off at `target`. |
| Sensor offset | Rotate in the item editor. | −5 to +5 °C, applied to the filtered sensor temperature. |
| Interface | Rotate in the item editor. | `NEW` or `OLD`. |
| Save an edited setting | Stop interacting in the item editor. | After 3 seconds, the value is saved to EEPROM and the display returns to the main screen. A double beep confirms the save. |
| Cancel carousel browsing | Leave the carousel untouched. | After 3 seconds, returns to the main screen without a confirmation beep. |

Changing a value in the menu makes a short beep. The encoder also gives short feedback while changing the quick target. A double beep marks automatic saving.

## Hardware and pins (v2.4)

### Low-voltage component layout

![Low-voltage component layout for the Arduino, LCD, DHT sensor, buzzer, encoder, and relay module](component_scheme.png.png)

The separate `high-voltage_circuit.png` image is intentionally not embedded or tracked for publication. It depicts mains wiring and is not a certified or reviewed design; do not use it as wiring guidance. See [SAFETY.md](SAFETY.md).

| Part / signal | Uno pin / connection |
| --- | --- |
| DHT11 data | D4 |
| Heater control output | D5 |
| Piezo buzzer | D6 |
| Rotary encoder A / CLK | D10 |
| Rotary encoder B / DT | D11 |
| Rotary encoder button / SW | D12 |
| 16×2 I²C LCD | I²C, address `0x27` |

The older v1.0 sketch uses a different output pin; check that version's source before wiring it. The heater output is a logic signal for a suitable, isolated driver. Do not connect a heater or mains wiring directly to an Arduino pin; mains-side installation should be handled by a qualified adult.

## Build and upload

Open `heater_controller_v2.4/heater_controller_v2.4.ino` in Arduino IDE. Keep the `.ino`, `.h`, and `.cpp` files together in the `heater_controller_v2.4` sketch folder. Select **Arduino Uno** and install these libraries in Library Manager:

- EncButton
- LiquidCrystal_I2C
- TroykaDHT

Compile first, then upload to the selected Uno port. To build an older release, open the `.ino` file whose name matches that release's folder.

## License and dependency status

The original project files are offered under the MIT License; see [LICENSE](LICENSE). This license applies only to files authored for this project. Third-party libraries are separate dependencies and keep their own terms; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). The TroykaDHT library currently has no explicit license identified in its installed metadata or upstream repository, so its redistribution status still needs confirmation.

## v2.4 source map

| File / function | Purpose |
| --- | --- |
| `heater_controller_v2.4.ino` — `setup()` | Initializes serial, settings, encoder, LCD, sensor, outputs, and startup screen. |
| `heater_controller_v2.4.ino` — `loop()` | Polls input, services sound, reads the sensor, updates heater/display, and saves the quick target when idle. |
| `App.h`, `AppState.cpp` | Shared pin definitions, types, function declarations, hardware objects, and application state. |
| `InputSettings.cpp` — `configureEncoder()` | Sets button polarity, debounce, click timing, encoder type, direction, and fast-step timing. |
| `InputSettings.cpp` — `processEncoder()` | Handles clicks, quick target adjustment, carousel movement, and edits. |
| `InputSettings.cpp` — `handleButtonHold()` | Opens Settings after a one-second hold. |
| `InputSettings.cpp` — `beginSettingEdit()`, `changeEditValue()` | Loads the selected setting and applies bounded rotary changes. |
| `InputSettings.cpp` — `handleMenuTimeout()`, `saveEditedSetting()` | Saves an edited value after inactivity and closes the settings screen. |
| `InputSettings.cpp` — `loadSettings()`, `saveSettings()` | Reads and writes validated values in EEPROM. |
| `InputSettings.cpp` — `shortBeep()`, `confirmationBeep()`, `serviceBuzzer()` | Produces short and double-button feedback without blocking the main loop. |
| `InputSettings.cpp` — `saveTemperatureWhenIdle()` | Saves the quick target after five seconds without encoder input. |
| `Climate.cpp` — `readSensorWhenDue()` | Reads DHT11 every two seconds, maintains a three-sample window, applies offset, and reports sensor errors. |
| `Climate.cpp` — `getMedianTemperature()` | Returns the middle value of the three temperature samples. |
| `Climate.cpp` — `updateHeater()` | Applies hysteresis and sets the heater-control output; disables heating on sensor error. |
| `DisplayUI.cpp` — `configureDisplay()`, `configureInterfaceGlyphs()` | Starts the LCD and loads its custom characters. |
| `DisplayUI.cpp` — `showStartupScreen()` | Shows the startup logo/version and plays the startup melody. |
| `DisplayUI.cpp` — `updateFanAnimation()` | Animates the fan during heating and holds frame A while idle. |
| `DisplayUI.cpp` — `updateDisplay()` | Selects the active screen and redraws it when its mode or values change. |
| `DisplayUI.cpp` — `showSettingsMenu()`, `showSettingEditor()` | Draws the settings carousel and the selected setting editor. |
| `DisplayUI.cpp` — `showMainScreen()`, `showNewMainScreen()`, `showOldMainScreen()` | Draws the selected main-screen layout. |
| `DisplayUI.cpp` — `showSettingScreen()`, `showSensorError()` | Draws the quick target screen or a sensor error. |
| `DisplayUI.cpp` — `printPadded()` | Prints a number with consistent field width. |

---

<a id="russian"></a>

# Heater Controller — по-русски

<p align="center">
  <a href="#english">🇬🇧 English</a> ·
  <a href="#russian">🇷🇺 Русский</a>
</p>

Контроллер температуры и влажности для мастерской на Arduino. Он считывает DHT11, выводит данные на LCD 16×2 с I²C и управляет выходом нагревателя с помощью энкодера.

> **Текущий релиз: v2.4** — скетч разделён на модули; доступны уставка температуры, гистерезис, смещение датчика, выбор интерфейса и анимированный значок вентилятора.

> **Безопасность:** это экспериментальный проект для хобби, а не сертифицированный термостат или устройство защиты. Перед сборкой, тестированием или публикацией прочитайте [SAFETY.md](SAFETY.md).

## Версии

| Версия | Описание |
| --- | --- |
| [v1.0](heater_controller_v1.0/) | Начальный экран температуры и влажности |
| [v1.4](heater_controller_v1.4/) | Энкодер, уставка и управление нагревом |
| [v1.5](heater_controller_v1.5/) | Переработка цикла и фильтрация показаний датчика |
| [v1.6](heater_controller_v1.6/) | Обновлённая графика и ограничения уставки |
| [v2.1](heater_controller_v2.1/) | Меню настроек, гистерезис и смещение датчика |
| [v2.2](heater_controller_v2.2/) | Выбор NEW/OLD и стартовый экран с номером версии |
| [v2.3](heater_controller_v2.3/) | Разделение кода на файлы и звуковые сигналы интерфейса |
| [v2.4](heater_controller_v2.4/) | Анимация вентилятора и мелодия запуска |

В папке каждого релиза есть `CHANGELOG.md`. Ниже показана схема низковольтных компонентов. Изображение сетевой проводки не включено в публичный README и исключено из Git: это не проверенная схема установки.

## Что умеет v2.4

- **Температура:** DHT11 опрашивается раз в две секунды. Медиана последних трёх измерений сглаживает кратковременные скачки.
- **Влажность:** отображается целым числом в процентах.
- **Нагрев:** включается при температуре не выше `уставка − гистерезис` и выключается при достижении уставки. При ошибке датчика выход нагрева отключается.
- **Экран:** LCD 16×2 с интерфейсами NEW и OLD. В NEW используются кастомные символы влажности, вентилятора, нагрева, градуса и термометра.
- **Вентилятор:** при включённом нагреве два кадра переключаются каждые 400 мс. Когда нагрев выключен, остаётся кадр A, а значок нагрева виден рядом с `OFF`.
- **Запуск:** показывает GREAMS и v2.4, пока звучат два коротких тона 400 Гц и один тон 600 Гц.
- **Хранение настроек:** значения записываются в EEPROM Arduino Uno и загружаются после перезапуска.

## Управление и настройки

| Управление / настройка | Действие | Диапазон / поведение |
| --- | --- | --- |
| Быстрая настройка уставки | Нажать энкодер на главном экране и вращать. Удерживать кнопку при вращении для крупного шага. | 1 °C за шаг или 5 °C при удержании; пределы 5–35 °C. Сохраняется после 5 секунд бездействия. |
| Вход в настройки | Удерживать кнопку энкодера на главном экране. | Меню откроется через 1 секунду. |
| Карусель настроек | Вращать для выбора, нажать для открытия пункта. | Уставка температуры, гистерезис, смещение датчика, интерфейс. Через 3 секунды бездействия возвращается главный экран. |
| Уставка температуры | Вращать энкодер в редакторе пункта. | 5–35 °C. |
| Гистерезис | Вращать энкодер в редакторе пункта. | 1–5 °C. Нагрев включается при `уставка − гистерезис` и отключается при достижении уставки. |
| Смещение датчика | Вращать энкодер в редакторе пункта. | От −5 до +5 °C; применяется к отфильтрованной температуре. |
| Интерфейс | Вращать энкодер в редакторе пункта. | `NEW` или `OLD`. |
| Сохранение пункта | После изменения ничего не нажимать и не вращать. | Через 3 секунды значение сохраняется в EEPROM, открывается главный экран и звучит двойной сигнал. |
| Выход из карусели без выбора | Оставить карусель бездействовать. | Через 3 секунды возврат на главный экран без сигнала подтверждения. |

Изменение значения в настройках сопровождается коротким сигналом. Быстрая настройка уставки тоже подаёт короткий сигнал при изменении; двойной сигнал означает автоматическое сохранение.

## Компоненты и пины (v2.4)

### Низковольтная схема компонентов

![Схема низковольтного подключения Arduino, LCD, датчика DHT, зуммера, энкодера и релейного модуля](component_scheme.png.png)

Отдельное изображение `high-voltage_circuit.png` намеренно не встраивается в README и не попадёт в публикацию через Git. На нём показана сетевая проводка; схема не сертифицирована и не проверена, не используйте её как руководство по подключению. См. [SAFETY.md](SAFETY.md).

| Компонент / сигнал | Пин Uno / подключение |
| --- | --- |
| Данные DHT11 | D4 |
| Выход управления нагревом | D5 |
| Пьезозуммер | D6 |
| Энкодер A / CLK | D10 |
| Энкодер B / DT | D11 |
| Кнопка энкодера / SW | D12 |
| LCD 16×2 с I²C | I²C, адрес `0x27` |

В v1.0 для выхода использован другой пин — перед сборкой проверьте исходник той версии. Выход нагревателя является логическим сигналом для подходящего изолированного драйвера. Не подключайте нагреватель или сетевое напряжение напрямую к выводу Arduino; сетевую часть должен монтировать квалифицированный взрослый.

## Сборка и загрузка

Откройте `heater_controller_v2.4/heater_controller_v2.4.ino` в Arduino IDE. Все `.ino`, `.h` и `.cpp` файлы должны находиться вместе в папке скетча `heater_controller_v2.4`. Выберите **Arduino Uno** и установите через Library Manager библиотеки:

- EncButton
- LiquidCrystal_I2C
- TroykaDHT

Сначала скомпилируйте проект, затем загрузите его на выбранный порт Uno. Для старого релиза открывайте `.ino` файл с именем, соответствующим папке этой версии.

## Лицензия и зависимости

Исходные файлы проекта распространяются под MIT License; см. [LICENSE](LICENSE). Лицензия распространяется только на файлы, созданные для этого проекта. Сторонние библиотеки остаются под своими лицензиями; см. [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). Для TroykaDHT пока не удалось найти явную лицензию ни в установленной метаинформации, ни в исходном репозитории, поэтому право на её распространение нужно уточнить.

## Структура v2.4: функции и файлы

| Файл / функция | Назначение |
| --- | --- |
| `heater_controller_v2.4.ino` — `setup()` | Запускает Serial, загружает настройки, инициализирует энкодер, LCD, датчик и выходы, затем показывает заставку. |
| `heater_controller_v2.4.ino` — `loop()` | Опрос энкодера, звука и датчика; обновление нагрева и экрана; сохранение быстрой уставки после паузы. |
| `App.h`, `AppState.cpp` | Общие пины, типы, объявления функций, аппаратные объекты и состояние приложения. |
| `InputSettings.cpp` — `configureEncoder()` | Настраивает кнопку, антидребезг, таймаут клика, тип и направление энкодера, ускоренный шаг. |
| `InputSettings.cpp` — `processEncoder()` | Обрабатывает клики, быструю настройку температуры, прокрутку карусели и редактирование. |
| `InputSettings.cpp` — `handleButtonHold()` | Открывает настройки после удержания кнопки в течение одной секунды. |
| `InputSettings.cpp` — `beginSettingEdit()`, `changeEditValue()` | Загружает выбранный параметр в редактор и ограничивает его значение допустимым диапазоном. |
| `InputSettings.cpp` — `handleMenuTimeout()`, `saveEditedSetting()` | Сохраняет отредактированное значение после паузы и закрывает экран настроек. |
| `InputSettings.cpp` — `loadSettings()`, `saveSettings()` | Проверяет и читает настройки EEPROM либо сохраняет новые значения. |
| `InputSettings.cpp` — `shortBeep()`, `confirmationBeep()`, `serviceBuzzer()` | Короткий и двойной сигнал обратной связи без задержки основного цикла. |
| `InputSettings.cpp` — `saveTemperatureWhenIdle()` | Сохраняет быструю уставку после пяти секунд бездействия энкодера. |
| `Climate.cpp` — `readSensorWhenDue()` | Опрос DHT11 раз в две секунды, ведение трёх измерений, применение смещения и обработка ошибки. |
| `Climate.cpp` — `getMedianTemperature()` | Возвращает среднее по порядку (медианное) значение трёх температурных измерений. |
| `Climate.cpp` — `updateHeater()` | Применяет гистерезис и управляет выходом нагревателя; отключает его при ошибке датчика. |
| `DisplayUI.cpp` — `configureDisplay()`, `configureInterfaceGlyphs()` | Запускает LCD и загружает пользовательские символы. |
| `DisplayUI.cpp` — `showStartupScreen()` | Показывает заставку/версию и проигрывает стартовую мелодию. |
| `DisplayUI.cpp` — `updateFanAnimation()` | Анимирует вентилятор во время нагрева и оставляет кадр A в режиме ожидания. |
| `DisplayUI.cpp` — `updateDisplay()` | Выбирает экран и перерисовывает его при смене режима или значений. |
| `DisplayUI.cpp` — `showSettingsMenu()`, `showSettingEditor()` | Показывают карусель настроек и редактор выбранного пункта. |
| `DisplayUI.cpp` — `showMainScreen()`, `showNewMainScreen()`, `showOldMainScreen()` | Отображают выбранный вариант главного экрана. |
| `DisplayUI.cpp` — `showSettingScreen()`, `showSensorError()` | Показывают быструю настройку температуры или сообщение об ошибке датчика. |
| `DisplayUI.cpp` — `printPadded()` | Выводит число в поле фиксированной ширины. |
