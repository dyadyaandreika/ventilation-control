#pragma once
#include <Arduino.h>

// ======================================================
//  НАСТРОЙКИ СИСТЕМЫ (хранятся в NVS, редактируются в веб)
// ======================================================

enum SensorRole : uint8_t { SENSOR_UNUSED = 0, SENSOR_SUPPLY, SENSOR_OUTLET, SENSOR_VREG };
enum RelayRole : uint8_t { RELAY_UNUSED = 0, RELAY_FAN_POWER, RELAY_DAMPER, RELAY_HEAT1, RELAY_HEAT2, RELAY_AUX };
enum LimitsMode : uint8_t { LIMITS_OFF = 0, LIMITS_DISPLAY, LIMITS_AUTO };
enum SysMode : uint8_t { MODE_OFF = 0, MODE_MANUAL, MODE_AUTO };
enum LogDetail : uint8_t { LOG_BASIC = 0, LOG_VERBOSE };

// Окно расписания: дни недели (бит0=Пн), время в минутах от 00:00, режим и уставка для AUTO
struct SchedEntry {
  uint8_t days;
  uint16_t startMin;
  uint16_t endMin;
  uint8_t mode;
  float setpoint;
};
#define SCHED_MAX 8

struct Settings {
  uint16_t version;

  // Сеть
  char wifi_ssid[33];
  char wifi_pass[65];
  char hostname[32];
  char ap_ssid[33];
  char ap_pass[65];

  // Устройства
  bool lcd_enabled;
  bool sensors_enabled;
  uint8_t sensor_role[2];
  uint8_t relay_role[4];
  uint8_t limits_mode;
  uint8_t ui_theme;   // 0 = неон, 1 = терминал, 2 = светлая

  // Клапан
  uint16_t damper_timeout_s;

  // Автоматика
  uint8_t mode;
  uint8_t auto_fan_speed;
  float supply_setpoint;
  float hysteresis;
  float stage2_delta;
  float overheat_limit;
  uint16_t fan_runon_s;
  bool service_bypass;

  // Время
  char ntp_server[64];
  uint16_t ntp_interval_min;
  char timezone[32];

  // Логирование
  bool syslog_enabled;
  char syslog_ip[16];
  uint16_t syslog_port;
  uint8_t log_level;
  bool serial_debug;

  // MQTT / Home Assistant
  bool mqtt_enabled;
  char mqtt_server[64];
  uint16_t mqtt_port;
  char mqtt_user[32];
  char mqtt_pass[64];
  char mqtt_topic[32];
  char mqtt_discovery[32];
  uint16_t mqtt_interval_s;

  // Gotify-уведомления
  bool gotify_enabled;
  char gotify_server[64];
  uint16_t gotify_port;
  char gotify_token[64];
  bool notify_alarms;
  bool notify_mode;
  bool notify_heat;
  bool notify_damper;
  bool notify_boot;
  bool notify_net;

  // ВАЖНО: новые поля добавлять ТОЛЬКО в конец структуры —
  // старый blob из NVS читается поверх дефолтов, вставка в середину
  // сдвигает все последующие поля и портит настройки.
  float heat_min_temp;
  bool lcd_clock_enabled;
  uint16_t lcd_clock_period_s;
  bool restore_state;
  float sensor_offset[2];
  uint16_t lcd_backlight_timeout_s;
  bool stuck_detect_enabled;
  bool freeze_enabled;
  float freeze_limit;
  uint16_t filter_hours_limit;
  bool weather_enabled;
  float weather_k;
  bool sched_enabled;
  SchedEntry sched[SCHED_MAX];
  bool web_enabled;
  bool api_control_enabled;   // команды и редактирование по сети (чтение открыто всегда)
  char api_token[33];         // X-API-Key; пустой = без токена
    // Датчик 3 — температура стабилизатора (VREG), не участвует в автоматике
  uint8_t sensor3_role;   // роль датчика 3 (по умолчанию SENSOR_VREG)
  float   sensor3_offset; // калибровка датчика 3

  // ROM-адреса датчиков DS18B20 (привязка к номеру): для миграции с индексной на ROM-привязку
  // 8 байт на датчик, 3 датчика максимум
  uint8_t sensor_rom[3][8];

  // Каноничная привязка: роль слота i работает вместе с cfg.sensor_rom[i]
  uint8_t bind_role[3];
  // Зима/Лето: 0 = авто, 1 = зима, 2 = лето; season_winter — решение авто-режима
  uint8_t season_mode;
  bool season_winter;
  float winter_on_temp;   // авто: переход в зиму при притоке <=
  float winter_off_temp;  // авто: переход в лето при притоке >=
  uint16_t purge_fan_speed;        // скорость вентилятора при продувке, %
  bool outlet_control_enabled;     // динамический режим: полоса на выходе
  float outlet_min_temp;           // ниже — нагрев разрешён
  float outlet_max_temp;           // выше — нагрев отключается до остывания
  bool smart_purge_enabled;        // умная продувка: окончание по дельте остывания выхода
  float purge_delta_temp;          // на сколько °C охладить выход за продувку
  bool vreg_alarm_enabled;         // уведомление о перегреве стабилизатора
  float vreg_alarm_temp;           // порог перегрева стабилизатора, °C
  bool notify_purge;               // тип уведомления: продувка вентилятора
  uint16_t season_stab_s;          // стабилизация притока перед авто-решением сезона, с
  // Обновления: сервер с JSON {build, version, url, notes}
  bool update_check_enabled;
  char update_url[128];
  uint16_t update_interval_min;
  bool notify_update;
};

extern Settings cfg;

void settingsInit();
void settingsLock();
void settingsUnlock();
void settingsSave();
void settingsFactoryReset();
void settingsDefaults(Settings& s);

const char* sensorRoleName(uint8_t role);
const char* relayRoleName(uint8_t role);
const char* modeName(uint8_t mode);
int relayIndexByRole(uint8_t role);
int sensorIndexByRole(uint8_t role);
uint8_t sensorRoleFor(int idx);    // роль слота привязки (bind_role)
float   sensorOffsetFor(int idx);  // калибровка слота (idx=2 → sensor3_offset)
void    sensorRomString(int idx, char* out, size_t len);  // строковое представление ROM (16 hex)
uint8_t settingsBindRole(uint8_t slot);
void    settingsBindRom(uint8_t slot, uint8_t out[8]);
void    settingsSetBind(uint8_t slot, const uint8_t rom[8], uint8_t role);