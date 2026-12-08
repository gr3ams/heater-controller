# v1.5

## English

- Reorganized the sketch into named functions for encoder input, sensing, heating, and display updates.
- Changed sensor polling to a timed, non-blocking two-second interval.
- Added a rolling three-sample median filter for temperature.
- Updated the LCD only when the displayed mode or value changes.
- Kept target-temperature editing and automatic save after five seconds idle.

## Русский

- Разделил скетч на функции для энкодера, датчика, нагрева и обновления экрана.
- Перевёл опрос датчика на таймер с интервалом две секунды без задержки основного цикла.
- Добавил медианный фильтр температуры по трём последним измерениям.
- Экран обновляется при смене режима или отображаемого значения.
- Сохранена настройка целевой температуры с автосохранением после пяти секунд бездействия.
