# HTTP API контроллера вентиляции

Базовый адрес: `http://<device-ip>` (или `http://ventilation-control.local`, в режиме точки доступа — `http://192.168.4.1`).

Все ответы — JSON (`application/json`), кроме страниц HTML и OTA. Кодировка UTF-8.

### Защита API (отдельно от веба)

- `web_enabled` — полное отключение веб-интерфейса и API. Восстановление: меню LCD «Web», MQTT `ventilation/cmd/web ON`. OTA через `espota` (порт 3232) работает и при выключенном вебе.
- `api_control_enabled` — отключение **команд и редактирования** по сети (`POST /api/cmd`, `POST /api/settings`, HTTP OTA). Чтение (`GET /api/*`) открыто всегда, веб-страницы отдаются. Восстановление: меню LCD «API», MQTT `ventilation/cmd/api_control ON`.
- `api_token` — если задан, команды/редактирование/HTTP OTA требуют заголовок `X-API-Key: <токен>` (401 без него). Веб-интерфейс хранит токен в localStorage браузера и подставляет автоматически; при 401 спрашивает токен. Значение токена не выдаётся через API (только признак `api_token_set`).

```bash
curl -X POST http://<device-ip>/api/cmd \
  -H "Content-Type: application/json" -H "X-API-Key: мойтокен" \
  -d '{"cmd":"fan","speed":50}'
```

---

## Страницы

| Метод | Путь | Описание |
|---|---|---|
| GET | `/` | Дашборд: статус, управление, график температур, OTA |
| GET | `/settings` | Страница настроек |
| GET | `/log` | Журнал событий (последние 60, RAM) |

---

## GET /api/status

Текущее состояние. Опрос дашбордом раз в 1 с.

```bash
curl http://<device-ip>/api/status
```

Поля:

| Поле | Тип | Описание |
|---|---|---|
| `temps` | [float,float] | Температуры датчиков 1/2, °C |
| `tempFound` | [bool,bool] | Датчик найден и даёт показания |
| `sensorRoles` | [str,str] | Роли датчиков («Приток», «Выход», «Не исп.») |
| `sensorCount` | int | Найдено датчиков на шине |
| `relays` | [bool×4] | Состояние реле 1–4 |
| `relayRoles` | [str×4] | Роли реле |
| `fan` | int | Скорость вентилятора, % |
| `mode` | str | `OFF` / `MANUAL` / `AUTO` |
| `limitsMode` | int | Концевики: 0 выкл, 1 отображение, 2 автоматика |
| `damper` | obj | `{state, stateId, open, closed}`; stateId: 0 закрыт, 1 закрывается, 2 открыт, 3 открывается… см. ниже |
| `heat` | obj | `{stages, requested, blocked}` — ступени 0–2, запрос, причина блокировки ("" = нет) |
| `runon` | bool | Выбег вентилятора после нагрева |
| `overheat` | bool | Защёлка перегрева выхода |
| `freeze` | bool | Защёлка защиты от замораживания |
| `stuck` | bool | Защёлка залипшего реле нагрева |
| `fanHours` | float | Наработка вентилятора, ч |
| `heatHours` | float | Наработка нагрева, ч |
| `filterDue` | bool | Пора заменить фильтр |
| `mqtt` | bool | Подключено к MQTT-брокеру |
| `enc` | obj | Энкодер: `{pos, delta, sw, clk, dt, hits}` (позиция, шаг, кнопка, уровни каналов, счётчик прерываний) |
| `ota` | str | Статус OTA |
| `fw` | str | Версия прошивки (меняется каждой сборкой) |
| `fwTs` | str | Время сборки |
| `resetReason` | str | Причина последнего сброса |
| `reboots` | int | Счётчик перезагрузок (NVS) |
| `ip` | str | IP устройства |
| `time` | str | Время `ДД.ММ ЧЧ:ММ:СС` |
| `ntp` | bool | Время синхронизировано |
| `wifi` | str | Статус Wi-Fi (`STA <ip>` / AP / нет связи) |
| `ap` | bool | Поднята точка доступа |
| `uptime` | int | Аптайм, с |
| `heap` / `heapMin` | int | Свободная RAM / минимум с загрузки, байт |
| `alarms` | [obj] | Аварии: `{t: текст, b: блокирующая}` |

`damper.stateId`: 0 `Закрыт`, 1 `Закрывается`, 2 `Открыт`, 3 `Открывается`, 4 `АВАРИЯ` (порядок enum DamperState: CLOSED, CLOSING, OPEN, OPENING, FAULT — уточняется по `state`).

---

## GET /api/settings

Все настройки одним JSON-объектом (поля совпадают с POST ниже).

```bash
curl http://<device-ip>/api/settings
```

## POST /api/settings

Изменение настроек. Передавайте только изменяемые поля (частичное обновление поддерживается).
Ответ: `{"success":true,"reboot_needed":false}` — `reboot_needed:true` при изменении Wi-Fi/hostname/AP.

```bash
curl -X POST http://<device-ip>/api/settings \
  -H "Content-Type: application/json" \
  -d '{"supply_setpoint":18,"auto_fan_speed":60}'
```

Поля и диапазоны:

| Поле | Тип / диапазон | Описание |
|---|---|---|
| `wifi_ssid` / `wifi_pass` | str ≤32 / ≤64 | Сеть STA (нужна перезагрузка) |
| `hostname` | str ≤31 | Имя устройства |
| `ap_ssid` / `ap_pass` | str ≤32 / ≤64 | Точка доступа при сбое Wi-Fi |
| `lcd_enabled` | bool | LCD-дисплей |
| `sensors_enabled` | bool | Датчики температуры |
| `sensor_role0/1` | 0–2 | 0 не исп., 1 приток/наружный, 2 выход |
| `relay_role0..3` | 0–5 | 0 не исп., 1 вентилятор, 2 клапан, 3 нагрев1, 4 нагрев2, 5 AUX |
| `limits_mode` | 0–2 | Концевики: выкл / отображение / автоматика |
| `ui_theme` | 0–1 | 0 неон, 1 терминал (ч/б) |
| `damper_timeout_s` | 5–300 | Таймаут хода клапана |
| `mode` | 0–2 | 0 OFF, 1 MANUAL, 2 AUTO |
| `auto_fan_speed` | 0–100 | Скорость вентилятора в AUTO |
| `heat_min_temp` | −30…50 | Порог начала нагрева в AUTO |
| `supply_setpoint` | −30…50 | Уставка притока |
| `hysteresis` | 0.5–10 | Гистерезис |
| `stage2_delta` | 0.5–20 | Порог 2-й ступени ниже 1-й |
| `overheat_limit` | 20–90 | Предел перегрева выхода |
| `fan_runon_s` | 0–600 | Выбег вентилятора после нагрева |
| `service_bypass` | bool | Сервисный обход блокировок нагрева |
| `restore_state` | bool | Восстанавливать ручное состояние после перезагрузки |
| `sensor_offset0/1` | −10…10 | Калибровка датчиков, °C |
| `stuck_detect_enabled` | bool | Детекция залипшего реле нагрева |
| `freeze_enabled` | bool | Защита от замораживания |
| `freeze_limit` | −30…30 | Порог замораживания выхода |
| `filter_hours_limit` | 0–20000 | Порог замены фильтра, ч (0 = выкл) |
| `weather_enabled` | bool | Погодозависимая уставка |
| `weather_k` | 0–3 | Коэффициент кривой |
| `sched_enabled` | bool | Расписание |
| `sched` | [8 obj] | Окна: `{days: бит0=Пн…бит6=Вс, start: мин, end: мин, mode: 0–2, sp: float}` |
| `ntp_server` | str ≤63 | NTP-сервер |
| `ntp_interval_min` | 1–1440 | Интервал синхронизации |
| `timezone` | str ≤31 | POSIX TZ, напр. `MSK-3` |
| `syslog_enabled` | bool | Syslog |
| `syslog_ip` / `syslog_port` | str ≤15 / 1–65535 | Адрес log-сервера |
| `log_level` | 0–1 | 0 основной, 1 подробный |
| `serial_debug` | bool | Отладочный вывод в Serial |
| `mqtt_enabled` | bool | MQTT |
| `mqtt_server` / `mqtt_port` | str ≤63 / 1–65535 | Брокер |
| `mqtt_user` / `mqtt_pass` | str ≤31 / ≤63 | Учётные данные |
| `mqtt_topic` | str ≤31 | Базовый топик (по умолчанию `ventilation`) |
| `mqtt_discovery` | str ≤31 | Префикс HA Discovery (`homeassistant`) |
| `mqtt_interval_s` | 60–3600 | Период публикации состояния (изменения публикуются сразу) |
| `gotify_enabled` | bool | Gotify-уведомления |
| `gotify_server` | str ≤63 | Хост без `http://` (префикс отсекается автоматически) |
| `gotify_port` | 1–65535 | Порт |
| `gotify_token` | str ≤63 | Токен приложения |
| `notify_alarms/mode/heat/damper/boot/net` | bool | Типы уведомлений |
| `lcd_clock_enabled` | bool | Часы в дежурном режиме LCD |
| `lcd_clock_period_s` | 5–600 | Период показа часов |
| `lcd_backlight_timeout_s` | 0–3600 | Таймаут подсветки (0 = всегда вкл) |
| `web_enabled` | bool | Веб-интерфейс и API (выключение — через LCD «Web» / MQTT `cmd/web ON`) |
| `api_control_enabled` | bool | Команды/редактирование по сети (чтение открыто всегда; восстановление — LCD «API» / MQTT `cmd/api_control ON`) |
| `api_token` | str ≤32 | Токен X-API-Key для команд/редактирования/HTTP OTA (пусто = без токена) |

---

## POST /api/cmd

Команды управления. Тело: `{"cmd":"<команда>", ...параметры}`.
Ответ: `{"success":true}` либо `{"success":false,"error":"..."}`.

| Команда | Параметры | Описание |
|---|---|---|
| `fan` | `speed: 0–100` | Скорость вентилятора (только MANUAL) |
| `mode` | `mode: 0–2` | OFF / MANUAL / AUTO |
| `damper` | `open: bool` | Клапан открыть/закрыть (только MANUAL) |
| `heat` | `stages: 0–2` | Ступени нагрева (только MANUAL; супервизор может блокировать) |
| `relay` | `idx: 0–3, on: bool` | Прямое управление реле (запрещено в AUTO; реле клапана идёт через запрос клапана) |
| `setpoint` | `value: float` | Уставка притока |
| `theme` | `theme: 0–1` | Тема веб-интерфейса |
| `gotify_test` | — | Тестовая отправка Gotify; ответ `{success, http, error}` |
| `stats_reset` | — | Сброс моточасов и напоминания о фильтре |
| `reboot` | — | Перезагрузка |
| `factory_reset` | — | Сброс настроек к заводским + перезагрузка |

```bash
curl -X POST http://<device-ip>/api/cmd -H "Content-Type: application/json" -d '{"cmd":"fan","speed":50}'
curl -X POST http://<device-ip>/api/cmd -H "Content-Type: application/json" -d '{"cmd":"mode","mode":2}'
```

---

## GET /api/history

История температур/состояний: RAM-буфер 1440 точек (24 ч, шаг 1 мин), в ответе ≤720 точек.

```json
{"step":2,"points":[[1766092800,12.5,18.0,50,1], ...]}
```

Точка: `[ts, supply, outlet, fan, heat]`; `ts` — epoch (0 если время не синхронизировано), температуры `null` при отсутствии датчика.

## GET /api/log

Журнал событий: последние 60 записей (RAM, очищается при перезагрузке), новые первыми.

```json
{"events":[{"ts":1766092800,"sev":2,"t":"Старт прошивки ..."}, ...]}
```

`sev`: 0 ERR, 1 WARN, 2 INFO (DEBUG в журнал не попадает).

---

## POST /ota/update

Обновление прошивки: multipart/form-data, поле `firmware` — файл `.bin`.
Защищено как API управления: при выключенном `api_control_enabled` или неверном `X-API-Key` — отказ (403).
Используется веб-дашбордом; альтернатива — `espota` (порт 3232, пароль из локального `secrets.h`), работает и при выключенном вебе.

---

## MQTT (Home Assistant)

Брокер и учётные данные задаются в настройках; значения по умолчанию — в локальном `secrets.h` (не публикуется).

| Топик | Направление | Содержимое |
|---|---|---|
| `ventilation/state` | устройство → | JSON состояния (поля как в /api/status + `supply_setpoint`, `climate_mode`, `climate_action`, `web_enabled`, `damper_relay`, `limit_open/closed`, `damper_fault`, `filter_due`) |
| `ventilation/availability` | устройство → | `online` / `offline` (retained, LWT) |
| `ventilation/cmd/fan` | → устройство | `0–100` |
| `ventilation/cmd/mode` | → устройство | `OFF` / `MANUAL` / `AUTO` |
| `ventilation/cmd/damper` | → устройство | `OPEN` / `CLOSE` |
| `ventilation/cmd/heat` | → устройство | `0` / `1` / `2` |
| `ventilation/cmd/setpoint` | → устройство | число, °C |
| `ventilation/cmd/climate_mode` | → устройство | `off` / `auto` / `heat` / `fan_only` (`heat` = AUTO с принудительным нагревом) |
| `ventilation/cmd/web` | → устройство | `ON` / `OFF` — веб-интерфейс и API |
| `ventilation/cmd/api_control` | → устройство | `ON` / `OFF` — команды и редактирование по сети |
| `ventilation/cmd/reboot` | → устройство | `PRESS` |

Discovery: `homeassistant/<component>/vent_<id>/config` — 25 сущностей устройства «Вентиляция»
(sensor ×8, binary_sensor ×10, number, select ×2, switch ×3, climate, button).
Состояние публикуется не чаще раза в минуту и немедленно при любом изменении; `expire_after` = 3 интервала.
Текущая температура climate — датчик выхода (фолбэк на приток); режим представлен только select-ом (без текстового дубликата).

---

## Примечания

- Чтение API открыто в локальной сети. Команды/редактирование/HTTP OTA защищены галочкой `api_control_enabled` и токеном `X-API-Key`; для полного отключения веб используйте `web_enabled=false`. Соединение HTTP без шифрования — токен защищает от случайного доступа, но не от перехвата внутри сети.
- Настройки хранятся в NVS; новые поля прошивки добавляются только в конец структуры (совместимость со старыми blob).
- Версия прошивки меняется каждой сборкой: `VERSION` + счётчик билдов + git-хэш.
