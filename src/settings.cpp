#include "settings.h"
#include "pins.h"
#include <Preferences.h>
#include <string.h>
#include "sensors.h"
// Опциональный локальный файл с реальными значениями (в .gitignore).
// Без него дефолты нейтральные: первый старт разворачивает точку доступа,
// сеть и всё остальное настраиваются через веб-интерфейс.
#if __has_include("secrets.h")
#include "secrets.h"
#else
#define DEF_WIFI_SSID   ""
#define DEF_WIFI_PASS   ""
#define DEF_AP_SSID     "Ventilation-Setup"
#define DEF_AP_PASS     "12345678"
#define DEF_MQTT_SERVER ""
#define DEF_MQTT_USER   ""
#define DEF_MQTT_PASS   ""
#define DEF_SYSLOG_IP   ""
#define DEF_OTA_PASS    "changeme123"
#endif

static const uint16_t SETTINGS_VERSION = 1;
static const char* NVS_NS = "vent";
static const char* NVS_KEY = "cfg";

Settings cfg;
static portMUX_TYPE cfgMux = portMUX_INITIALIZER_UNLOCKED;
static Preferences prefs;

void settingsLock()   { portENTER_CRITICAL(&cfgMux); }
void settingsUnlock() { portEXIT_CRITICAL(&cfgMux); }

void settingsDefaults(Settings& s) {
  memset(&s, 0, sizeof(s));
  s.version = SETTINGS_VERSION;

  strlcpy(s.wifi_ssid, DEF_WIFI_SSID, sizeof(s.wifi_ssid));
  strlcpy(s.wifi_pass, DEF_WIFI_PASS, sizeof(s.wifi_pass));
  strlcpy(s.hostname, "ventilation-control", sizeof(s.hostname));
  strlcpy(s.ap_ssid, DEF_AP_SSID, sizeof(s.ap_ssid));
  strlcpy(s.ap_pass, DEF_AP_PASS, sizeof(s.ap_pass));

  s.lcd_enabled = true;
  s.sensors_enabled = true;
  s.sensor_role[0] = SENSOR_SUPPLY;
  s.sensor_role[1] = SENSOR_OUTLET;
  s.relay_role[0] = RELAY_FAN_POWER;
  s.relay_role[1] = RELAY_DAMPER;
  s.relay_role[2] = RELAY_HEAT1;
  s.relay_role[3] = RELAY_HEAT2;
  s.limits_mode = LIMITS_DISPLAY;
  s.ui_theme = 0;

  s.damper_timeout_s = 60;

  s.mode = MODE_MANUAL;
  s.auto_fan_speed = 50;
  s.heat_min_temp = 5.0f;
  s.lcd_clock_enabled = true;
  s.lcd_clock_period_s = 30;
  s.restore_state = true;
  s.sensor_offset[0] = 0.0f;
  s.sensor_offset[1] = 0.0f;
  s.lcd_backlight_timeout_s = 60;
  s.stuck_detect_enabled = true;
  s.freeze_enabled = true;
  s.freeze_limit = 5.0f;
  s.filter_hours_limit = 2000;
  s.weather_enabled = false;
  s.weather_k = 0.5f;
  s.sched_enabled = false;
  memset(s.sched, 0, sizeof(s.sched));
  s.web_enabled = true;
  s.api_control_enabled = true;
  s.api_token[0] = '\0';
  s.sensor3_role = SENSOR_VREG;
  s.sensor3_offset = 0.0f;

  // ROM-адреса датчиков: 0 = не привязан
  memset(s.sensor_rom, 0, sizeof(s.sensor_rom));
  memset(s.bind_role, 0, sizeof(s.bind_role));

  s.supply_setpoint = 15.0f;
  s.hysteresis = 2.0f;
  s.stage2_delta = 3.0f;
  s.overheat_limit = 40.0f;
  s.fan_runon_s = 60;
  s.service_bypass = false;

  strlcpy(s.ntp_server, "pool.ntp.org", sizeof(s.ntp_server));
  s.ntp_interval_min = 60;
  strlcpy(s.timezone, "MSK-3", sizeof(s.timezone));

  s.syslog_enabled = (DEF_SYSLOG_IP[0] != '\0');
  strlcpy(s.syslog_ip, DEF_SYSLOG_IP, sizeof(s.syslog_ip));
  s.syslog_port = 514;
  s.log_level = LOG_BASIC;
  s.serial_debug = false;

  s.mqtt_enabled = true;
  strlcpy(s.mqtt_server, DEF_MQTT_SERVER, sizeof(s.mqtt_server));
  s.mqtt_port = 1883;
  strlcpy(s.mqtt_user, DEF_MQTT_USER, sizeof(s.mqtt_user));
  strlcpy(s.mqtt_pass, DEF_MQTT_PASS, sizeof(s.mqtt_pass));
  strlcpy(s.mqtt_topic, "ventilation", sizeof(s.mqtt_topic));
  strlcpy(s.mqtt_discovery, "homeassistant", sizeof(s.mqtt_discovery));
  s.mqtt_interval_s = 60;

  s.gotify_enabled = false;
  s.gotify_server[0] = '\0';
  s.gotify_port = 80;
  s.gotify_token[0] = '\0';
  s.notify_alarms = true;
  s.notify_mode = true;
  s.notify_heat = true;
  s.notify_damper = false;
  s.notify_boot = true;
  s.notify_net = false;

  s.season_mode = 0;        // авто
  s.season_winter = true;   // стартовое решение авто — зима (безопаснее для морозов)
  s.winter_on_temp = 8.0f;
  s.winter_off_temp = 12.0f;
  s.purge_fan_speed = 30;
  s.outlet_control_enabled = false;
  s.outlet_min_temp = 30.0f;
  s.outlet_max_temp = 45.0f;
  s.smart_purge_enabled = false;
  s.purge_delta_temp = 5.0f;
  s.vreg_alarm_enabled = true;
  s.vreg_alarm_temp = 60.0f;
  s.notify_purge = true;
  s.season_stab_s = 180;
  s.update_check_enabled = false;
  s.update_url[0] = '\0';
  s.update_interval_min = 60;
  s.notify_update = true;
}

void settingsInit() {
  Settings def;
  settingsDefaults(def);
  cfg = def;
  prefs.begin(NVS_NS, true);
  size_t len = prefs.getBytes(NVS_KEY, &cfg, sizeof(cfg));
  prefs.end();
  if (len < sizeof(uint16_t) || cfg.version != SETTINGS_VERSION) {
    cfg = def;
  } else if (len < sizeof(cfg)) {
    // getBytes зануляет всё после записанных len байт; поля, добавленные в конец
    // структуры новыми прошивками, теряют дефолт (становятся 0). Возвращаем хвост
    // из def — сохранённые поля идут подряд в начале blob и остаются как есть.
    memcpy((uint8_t*)&cfg + len, (uint8_t*)&def + len, sizeof(cfg) - len);
    settingsSave();
  }
  // разовая починка полей, уже успевших сохраниться занулёнными битой миграцией
  if (cfg.season_stab_s < 30) {
    cfg.season_stab_s = def.season_stab_s;
    settingsSave();
  }
  // миграция: старые ролевые поля -> bind_role (ром, если известен, уже в sensor_rom)
  bool anyBind = cfg.bind_role[0] || cfg.bind_role[1] || cfg.bind_role[2];
  if (!anyBind) {
    cfg.bind_role[0] = cfg.sensor_role[0];
    cfg.bind_role[1] = cfg.sensor_role[1];
    cfg.bind_role[2] = cfg.sensor3_role;
  }
}

uint8_t settingsBindRole(uint8_t slot) {
  uint8_t r = 0;
  if (slot < MAX_SENSORS) {
    settingsLock();
    r = cfg.bind_role[slot];
    settingsUnlock();
  }
  return r;
}

void settingsBindRom(uint8_t slot, uint8_t out[8]) {
  memset(out, 0, 8);
  if (slot < MAX_SENSORS) {
    settingsLock();
    memcpy(out, cfg.sensor_rom[slot], 8);
    settingsUnlock();
  }
}

void settingsSetBind(uint8_t slot, const uint8_t rom[8], uint8_t role) {
  if (slot >= MAX_SENSORS) return;
  settingsLock();
  memcpy(cfg.sensor_rom[slot], rom, 8);
  cfg.bind_role[slot] = role;
  settingsUnlock();
}

// Вызывать БЕЗ удержания блокировки: копирование под lock, запись NVS вне lock
void settingsSave() {
  Settings copy;
  settingsLock();
  memcpy(&copy, &cfg, sizeof(copy));
  settingsUnlock();
  prefs.begin(NVS_NS, false);
  prefs.putBytes(NVS_KEY, &copy, sizeof(copy));
  prefs.end();
}

void settingsFactoryReset() {
  settingsLock();
  settingsDefaults(cfg);
  settingsUnlock();
  settingsSave();
}

const char* sensorRoleName(uint8_t role) {
  switch (role) {
    case SENSOR_SUPPLY: return "Приток";
    case SENSOR_OUTLET: return "Выход";
    case SENSOR_VREG:   return "Стабилизатор";
    default: return "Не исп.";
  }
}

const char* relayRoleName(uint8_t role) {
  switch (role) {
    case RELAY_FAN_POWER: return "Вентилятор";
    case RELAY_DAMPER:    return "Клапан";
    case RELAY_HEAT1:     return "Нагрев 1";
    case RELAY_HEAT2:     return "Нагрев 2";
    case RELAY_AUX:       return "AUX";
    default: return "Не исп.";
  }
}

const char* modeName(uint8_t mode) {
  switch (mode) {
    case MODE_OFF:    return "OFF";
    case MODE_MANUAL: return "MANUAL";
    case MODE_AUTO:   return "AUTO";
    default: return "?";
  }
}

int relayIndexByRole(uint8_t role) {
  int idx = -1;
  settingsLock();
  for (int i = 0; i < RELAY_COUNT; i++) {
    if (cfg.relay_role[i] == role) { idx = i; break; }
  }
  settingsUnlock();
  return idx;
}

// sensorIndexByRole реализован в sensors.cpp — роль привязана к ROM найденного датчика

// Строка ROM целиком: 16 hex-символов ("28FFAABBCCDDEEFF")
void sensorRomString(int idx, char* out, size_t len) {
  if (idx < 0 || idx >= MAX_SENSORS) {
    strlcpy(out, "none", len);
    return;
  }
  uint8_t rom[8];
  settingsBindRom((uint8_t)idx, rom);
  if (rom[0] == 0) { strlcpy(out, "none", len); return; }
  snprintf(out, len, "%02X%02X%02X%02X%02X%02X%02X%02X",
           rom[0], rom[1], rom[2], rom[3], rom[4], rom[5], rom[6], rom[7]);
}