# v2.3

## English

- Split the firmware into `App.h`, `AppState.cpp`, `InputSettings.cpp`, `Climate.cpp`, and `DisplayUI.cpp` modules.
- Added short beeps while navigating the settings carousel and changing values.
- Added a double beep when a setting or quick target is saved.
- Kept the settings-carousel idle exit silent when no setting was selected.
- Preserved v2.2 behavior and both display layouts.

## Русский

- Разделил прошивку на модули `App.h`, `AppState.cpp`, `InputSettings.cpp`, `Climate.cpp` и `DisplayUI.cpp`.
- Добавлены короткие сигналы при прокрутке карусели настроек и изменении значений.
- Добавлен двойной сигнал при сохранении настройки или быстрой уставки.
- Выход из карусели по таймауту без выбора настройки остался без звукового подтверждения.
- Сохранены логика v2.2 и оба варианта интерфейса.
