#include "web_server.h"
#include "web_pages.h"
#include "pins.h"
#include "settings.h"
#include "logger.h"
#include "timesync.h"
#include "wifi_manager.h"
#include "sensors.h"
#include "relays.h"
#include "fan.h"
#include "encoder_input.h"
#include "ota_manager.h"
#include "automation.h"
#include "damper.h"
#include "heater.h"
#include "mqtt_ha.h"
#include "alarms.h"
#include "gotify.h"
#include "stats.h"
#include "history.h"
#include "update_check.h"
#include <math.h>
#include <WebServer.h>
#include <WiFi.h>
#include <ArduinoJson.h>

#ifndef FW_VERSION
#define FW_VERSION "dev"
#endif
#ifndef FW_BUILD_TS
#define FW_BUILD_TS ""
#endif

static WebServer server(80);

static bool apiControlGuard();

// ======================================================
//  СТАТУС
// ======================================================
static void handleStatus() {
  JsonDocument doc;

  JsonArray temps = doc["temps"].to<JsonArray>();
  JsonArray found = doc["tempFound"].to<JsonArray>();
  JsonArray sroles = doc["sensorRoles"].to<JsonArray>();
  JsonArray det = doc["det"].to<JsonArray>();   // найденные датчики: rom + роль
  for (int i = 0; i < MAX_SENSORS; i++) {
    temps.add(sensorTemp(i));
    found.add(sensorPresent(i));
    sroles.add(sensorRoleName(sensorRoleFor(i)));
    uint8_t rom[8];
    sensorDetRom(i, rom);
    if (rom[0]) {
      JsonObject d = det.add<JsonObject>();
      char hex[17];
      snprintf(hex, sizeof(hex), "%02X%02X%02X%02X%02X%02X%02X%02X",
               rom[0], rom[1], rom[2], rom[3], rom[4], rom[5], rom[6], rom[7]);
      d["rom"] = hex;
      d["role"] = sensorRoleFor(i);
      d["i"] = i;
    }
  }
  doc["sensorCount"] = sensorCount();

  JsonArray relays = doc["relays"].to<JsonArray>();
  JsonArray rroles = doc["relayRoles"].to<JsonArray>();
  for (int i = 0; i < RELAY_COUNT; i++) {
    relays.add(relayGet(i));
    uint8_t role;
    settingsLock();
    role = cfg.relay_role[i];
    settingsUnlock();
    rroles.add(relayRoleName(role));
  }

  doc["fan"] = fanGet();
  settingsLock();
  uint8_t mode = cfg.mode;
  uint8_t limitsMode = cfg.limits_mode;
  bool bypass = cfg.service_bypass;
  settingsUnlock();
  doc["mode"] = modeName(mode);
  doc["limitsMode"] = limitsMode;
  doc["serviceBypass"] = bypass;

  JsonObject damper = doc["damper"].to<JsonObject>();
  damper["state"] = damperStateName();
  damper["stateId"] = (uint8_t)damperGetState();
  damper["open"] = damperLimitOpen();
  damper["closed"] = damperLimitClosed();

  JsonObject heat = doc["heat"].to<JsonObject>();
  heat["stages"] = heaterGet();
  heat["requested"] = automationHeatRequested();
  const char* block = automationHeatBlockReason();
  heat["blocked"] = block ? block : "";
  doc["runon"] = automationRunon();
  doc["purge"] = automationPurgeActive();
  {
    uint16_t ps;
    settingsLock();
    ps = cfg.purge_fan_speed;
    settingsUnlock();
    doc["purgeSpeed"] = ps;
  }
  doc["outletHold"] = automationOutletHold();
  doc["vregHot"] = automationVregHot();
  doc["updateAvail"] = updateAvailable();
  doc["updateServer"] = updateServerVersion();
  doc["updateServerBuild"] = updateServerBuild();
  doc["winter"] = automationWinterActive();
  {
    uint8_t sm;
    settingsLock();
    sm = cfg.season_mode;
    settingsUnlock();
    doc["seasonMode"] = sm;
  }
  doc["overheat"] = automationOverheat();
  doc["freeze"] = automationFreeze();
  doc["stuck"] = automationStuck();
  doc["fanHours"] = statsFanHours();
  doc["heatHours"] = statsHeatHours();
  doc["filterDue"] = statsFilterDue();
  doc["mqtt"] = mqttConnected();

  doc["ota"] = otaBusy() ? "OTA выполняется..." : "OTA: Готов";
  doc["fw"] = FW_VERSION;
  doc["fwTs"] = FW_BUILD_TS;
  doc["resetReason"] = statsResetReason();
  doc["reboots"] = statsReboots();
  doc["ip"] = wifiConnected() ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
  doc["time"] = timeString();
  doc["ntp"] = timeSynced();
  doc["wifi"] = wifiStatusText();
  doc["ap"] = wifiIsAP();
  doc["uptime"] = millis() / 1000;
  doc["heap"] = ESP.getFreeHeap();
  doc["heapMin"] = ESP.getMinFreeHeap();

  // ROM-адреса датчиков (16 hex + NUL)
  for (int i = 0; i < MAX_SENSORS; i++) {
    char rom[17];
    sensorRomString(i, rom, sizeof(rom));
    doc["rom" + String(i)] = rom;
  }

  JsonArray alarms = doc["alarms"].to<JsonArray>();
  AlarmItem alarmList[12];
  int alarmCount = alarmsCollect(alarmList, 12);
  for (int i = 0; i < alarmCount; i++) {
    JsonObject a = alarms.add<JsonObject>();
    a["t"] = alarmList[i].text;
    a["b"] = alarmList[i].blocking;
  }

  String out;
  serializeJson(doc, out);
  server.send(200, "application/json", out);
}

// ======================================================
//  ИСТОРИЯ / ЖУРНАЛ
// ======================================================
static void handleHistory() {
  static HistPoint hbuf[1440];
  uint16_t n = historyCopy(hbuf, 1440);
  uint16_t step = (n + 719) / 720;   // не более 720 точек в ответе
  if (step < 1) step = 1;
  String out;
  out.reserve(32768);
  out = "{\"step\":";
  out += step;
  out += ",\"points\":[";
  bool first = true;
  for (uint16_t i = 0; i < n; i += step) {
    const HistPoint& p = hbuf[i];
    char s[16], o[16], row[96];
    if (isnan(p.supply)) strcpy(s, "null"); else snprintf(s, sizeof(s), "%.1f", p.supply);
    if (isnan(p.outlet)) strcpy(o, "null"); else snprintf(o, sizeof(o), "%.1f", p.outlet);
    snprintf(row, sizeof(row), "[%lu,%s,%s,%u,%u]", (unsigned long)p.ts, s, o, p.fan, p.heat);
    if (!first) out += ',';
    out += row;
    first = false;
  }
  out += "]}";
  server.send(200, "application/json", out);
}

static void handleLog() {
  static LogEvent ev[60];
  uint8_t n = logRingCopy(ev, 60);
  JsonDocument doc;
  JsonArray arr = doc["events"].to<JsonArray>();
  for (uint8_t i = 0; i < n; i++) {
    JsonObject e = arr.add<JsonObject>();
    e["ts"] = ev[i].ts;
    e["sev"] = ev[i].sev;
    e["t"] = ev[i].text;
  }
  String out;
  serializeJson(doc, out);
  server.send(200, "application/json", out);
}

// ======================================================
//  НАСТРОЙКИ
// ======================================================
static void handleSettingsGet() {
  JsonDocument doc;
  settingsLock();
  doc["wifi_ssid"] = cfg.wifi_ssid;
  doc["wifi_pass"] = cfg.wifi_pass;
  doc["hostname"] = cfg.hostname;
  doc["ap_ssid"] = cfg.ap_ssid;
  doc["ap_pass"] = cfg.ap_pass;
  doc["lcd_enabled"] = cfg.lcd_enabled;
  doc["sensors_enabled"] = cfg.sensors_enabled;
  doc["season_mode"] = cfg.season_mode;
  doc["season_winter"] = cfg.season_winter;
  doc["winter_on_temp"] = cfg.winter_on_temp;
  doc["winter_off_temp"] = cfg.winter_off_temp;
  doc["purge_fan_speed"] = cfg.purge_fan_speed;
  doc["outlet_control_enabled"] = cfg.outlet_control_enabled;
  doc["outlet_min_temp"] = cfg.outlet_min_temp;
  doc["outlet_max_temp"] = cfg.outlet_max_temp;
  doc["smart_purge_enabled"] = cfg.smart_purge_enabled;
  doc["purge_delta_temp"] = cfg.purge_delta_temp;
  doc["vreg_alarm_enabled"] = cfg.vreg_alarm_enabled;
  doc["vreg_alarm_temp"] = cfg.vreg_alarm_temp;
  doc["notify_purge"] = cfg.notify_purge;
  doc["season_stab_s"] = cfg.season_stab_s;
  doc["update_check_enabled"] = cfg.update_check_enabled;
  doc["update_url"] = cfg.update_url;
  doc["update_interval_min"] = cfg.update_interval_min;
  doc["notify_update"] = cfg.notify_update;
  doc["sensor_role0"] = cfg.bind_role[0];
  doc["sensor_role1"] = cfg.bind_role[1];
  doc["sensor_role2"] = cfg.bind_role[2];
  JsonArray binds = doc["binds"].to<JsonArray>();
  for (int i = 0; i < MAX_SENSORS; i++) {
    char hex[17] = "";
    sensorRomString(i, hex, sizeof(hex));
    if (strcmp(hex, "none") == 0) continue;
    JsonObject b = binds.add<JsonObject>();
    b["rom"] = hex;
    b["role"] = cfg.bind_role[i];
  }
  for (int i = 0; i < RELAY_COUNT; i++) {
    char key[16];
    snprintf(key, sizeof(key), "relay_role%d", i);
    doc[key] = cfg.relay_role[i];
  }
  doc["limits_mode"] = cfg.limits_mode;
  doc["ui_theme"] = cfg.ui_theme;
  doc["lcd_clock_enabled"] = cfg.lcd_clock_enabled;
  doc["lcd_clock_period_s"] = cfg.lcd_clock_period_s;
  doc["restore_state"] = cfg.restore_state;
  doc["sensor_offset0"] = cfg.sensor_offset[0];
  doc["sensor_offset1"] = cfg.sensor_offset[1];
  doc["sensor_offset2"] = cfg.sensor3_offset;
  doc["lcd_backlight_timeout_s"] = cfg.lcd_backlight_timeout_s;
  doc["stuck_detect_enabled"] = cfg.stuck_detect_enabled;
  doc["freeze_enabled"] = cfg.freeze_enabled;
  doc["freeze_limit"] = cfg.freeze_limit;
  doc["filter_hours_limit"] = cfg.filter_hours_limit;
  doc["weather_enabled"] = cfg.weather_enabled;
  doc["weather_k"] = cfg.weather_k;
  doc["sched_enabled"] = cfg.sched_enabled;
  doc["web_enabled"] = cfg.web_enabled;
  doc["api_control_enabled"] = cfg.api_control_enabled;
  doc["api_token_set"] = cfg.api_token[0] != '\0';   // само значение токена не отдаём
  JsonArray sa = doc["sched"].to<JsonArray>();
  for (int i = 0; i < SCHED_MAX; i++) {
    JsonObject e = sa.add<JsonObject>();
    e["days"] = cfg.sched[i].days;
    e["start"] = cfg.sched[i].startMin;
    e["end"] = cfg.sched[i].endMin;
    e["mode"] = cfg.sched[i].mode;
    e["sp"] = cfg.sched[i].setpoint;
  }
  doc["damper_timeout_s"] = cfg.damper_timeout_s;
  doc["mode"] = cfg.mode;
  doc["auto_fan_speed"] = cfg.auto_fan_speed;
  doc["heat_min_temp"] = cfg.heat_min_temp;
  doc["supply_setpoint"] = cfg.supply_setpoint;
  doc["hysteresis"] = cfg.hysteresis;
  doc["stage2_delta"] = cfg.stage2_delta;
  doc["overheat_limit"] = cfg.overheat_limit;
  doc["fan_runon_s"] = cfg.fan_runon_s;
  doc["service_bypass"] = cfg.service_bypass;
  doc["ntp_server"] = cfg.ntp_server;
  doc["ntp_interval_min"] = cfg.ntp_interval_min;
  doc["timezone"] = cfg.timezone;
  doc["syslog_enabled"] = cfg.syslog_enabled;
  doc["syslog_ip"] = cfg.syslog_ip;
  doc["syslog_port"] = cfg.syslog_port;
  doc["log_level"] = cfg.log_level;
  doc["serial_debug"] = cfg.serial_debug;
  doc["mqtt_enabled"] = cfg.mqtt_enabled;
  doc["mqtt_server"] = cfg.mqtt_server;
  doc["mqtt_port"] = cfg.mqtt_port;
  doc["mqtt_user"] = cfg.mqtt_user;
  doc["mqtt_pass"] = cfg.mqtt_pass;
  doc["mqtt_topic"] = cfg.mqtt_topic;
  doc["mqtt_discovery"] = cfg.mqtt_discovery;
  doc["mqtt_interval_s"] = cfg.mqtt_interval_s;
  doc["gotify_enabled"] = cfg.gotify_enabled;
  doc["gotify_server"] = cfg.gotify_server;
  doc["gotify_port"] = cfg.gotify_port;
  doc["gotify_token"] = cfg.gotify_token;
  doc["notify_alarms"] = cfg.notify_alarms;
  doc["notify_mode"] = cfg.notify_mode;
  doc["notify_heat"] = cfg.notify_heat;
  doc["notify_damper"] = cfg.notify_damper;
  doc["notify_boot"] = cfg.notify_boot;
  doc["notify_net"] = cfg.notify_net;
  settingsUnlock();
  String out;
  serializeJson(doc, out);
  server.send(200, "application/json", out);
}

static bool apiControlGuard();

static void handleSettingsPost() {
  if (!apiControlGuard()) return;
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, server.arg("plain"));
  if (err) {
    server.send(400, "application/json", "{\"success\":false,\"error\":\"bad json\"}");
    return;
  }

  char oldSsid[33], oldPass[65], oldHost[32], oldApSsid[33], oldApPass[65];
  settingsLock();
  strlcpy(oldSsid, cfg.wifi_ssid, sizeof(oldSsid));
  strlcpy(oldPass, cfg.wifi_pass, sizeof(oldPass));
  strlcpy(oldHost, cfg.hostname, sizeof(oldHost));
  strlcpy(oldApSsid, cfg.ap_ssid, sizeof(oldApSsid));
  strlcpy(oldApPass, cfg.ap_pass, sizeof(oldApPass));
  settingsUnlock();

  auto putStr = [&](const char* key, char* dst, size_t n) {
    if (doc[key].is<const char*>()) strlcpy(dst, doc[key].as<const char*>(), n);
  };
  auto putBool = [&](const char* key, bool& dst) {
    if (doc[key].is<bool>()) dst = doc[key].as<bool>();
  };
  auto putU8 = [&](const char* key, uint8_t& dst, uint8_t lo, uint8_t hi) {
    if (doc[key].is<int>()) dst = (uint8_t)constrain(doc[key].as<int>(), (int)lo, (int)hi);
  };
  auto putU16 = [&](const char* key, uint16_t& dst, uint16_t lo, uint16_t hi) {
    if (doc[key].is<int>()) dst = (uint16_t)constrain(doc[key].as<int>(), (int)lo, (int)hi);
  };
  auto putFloat = [&](const char* key, float& dst, float lo, float hi) {
    if (doc[key].is<float>() || doc[key].is<int>()) dst = constrain(doc[key].as<float>(), lo, hi);
  };

  settingsLock();
  putStr("wifi_ssid", cfg.wifi_ssid, sizeof(cfg.wifi_ssid));
  putStr("wifi_pass", cfg.wifi_pass, sizeof(cfg.wifi_pass));
  putStr("hostname", cfg.hostname, sizeof(cfg.hostname));
  putStr("ap_ssid", cfg.ap_ssid, sizeof(cfg.ap_ssid));
  putStr("ap_pass", cfg.ap_pass, sizeof(cfg.ap_pass));
  putBool("lcd_enabled", cfg.lcd_enabled);
  putBool("sensors_enabled", cfg.sensors_enabled);
  putU8("sensor_role0", cfg.bind_role[0], 0, 3);
  putU8("sensor_role1", cfg.bind_role[1], 0, 3);
  putU8("sensor_role2", cfg.bind_role[2], 0, 3);
  putU8("season_mode", cfg.season_mode, 0, 2);
  putFloat("winter_on_temp", cfg.winter_on_temp, -30.0f, 50.0f);
  putFloat("winter_off_temp", cfg.winter_off_temp, -30.0f, 50.0f);
  putU16("purge_fan_speed", cfg.purge_fan_speed, 10, 100);
  putBool("outlet_control_enabled", cfg.outlet_control_enabled);
  putFloat("outlet_min_temp", cfg.outlet_min_temp, -30.0f, 90.0f);
  putFloat("outlet_max_temp", cfg.outlet_max_temp, -30.0f, 90.0f);
  putBool("smart_purge_enabled", cfg.smart_purge_enabled);
  putFloat("purge_delta_temp", cfg.purge_delta_temp, 1.0f, 30.0f);
  putBool("vreg_alarm_enabled", cfg.vreg_alarm_enabled);
  putFloat("vreg_alarm_temp", cfg.vreg_alarm_temp, 30.0f, 120.0f);
  putBool("notify_purge", cfg.notify_purge);
  putU16("season_stab_s", cfg.season_stab_s, 30, 900);
  putBool("update_check_enabled", cfg.update_check_enabled);
  putStr("update_url", cfg.update_url, sizeof(cfg.update_url));
  putU16("update_interval_min", cfg.update_interval_min, 5, 1440);
  putBool("notify_update", cfg.notify_update);
  for (int i = 0; i < RELAY_COUNT; i++) {
    char key[16];
    snprintf(key, sizeof(key), "relay_role%d", i);
    putU8(key, cfg.relay_role[i], 0, 5);
  }
  putU8("limits_mode", cfg.limits_mode, 0, 2);
  putU8("ui_theme", cfg.ui_theme, 0, 3);
  putBool("lcd_clock_enabled", cfg.lcd_clock_enabled);
  putU16("lcd_clock_period_s", cfg.lcd_clock_period_s, 5, 600);
  putBool("restore_state", cfg.restore_state);
  putFloat("sensor_offset0", cfg.sensor_offset[0], -10.0f, 10.0f);
  putFloat("sensor_offset1", cfg.sensor_offset[1], -10.0f, 10.0f);
  putFloat("sensor_offset2", cfg.sensor3_offset, -10.0f, 10.0f);
  putU16("lcd_backlight_timeout_s", cfg.lcd_backlight_timeout_s, 0, 3600);
  putBool("stuck_detect_enabled", cfg.stuck_detect_enabled);
  putBool("freeze_enabled", cfg.freeze_enabled);
  putFloat("freeze_limit", cfg.freeze_limit, -30.0f, 30.0f);
  putU16("filter_hours_limit", cfg.filter_hours_limit, 0, 20000);
  putBool("weather_enabled", cfg.weather_enabled);
  putFloat("weather_k", cfg.weather_k, 0.0f, 3.0f);
  putBool("sched_enabled", cfg.sched_enabled);
  putBool("web_enabled", cfg.web_enabled);
  putBool("api_control_enabled", cfg.api_control_enabled);
  putStr("api_token", cfg.api_token, sizeof(cfg.api_token));
  if (doc["sched"].is<JsonArray>()) {
    JsonArray sa = doc["sched"].as<JsonArray>();
    int i = 0;
    for (JsonObject e : sa) {
      if (i >= SCHED_MAX) break;
      cfg.sched[i].days = (uint8_t)(e["days"] | 0);
      cfg.sched[i].startMin = (uint16_t)constrain((int)(e["start"] | 0), 0, 1439);
      cfg.sched[i].endMin = (uint16_t)constrain((int)(e["end"] | 0), 0, 1440);
      cfg.sched[i].mode = (uint8_t)constrain((int)(e["mode"] | 0), 0, 2);
      cfg.sched[i].setpoint = constrain((float)(e["sp"] | 15.0f), -30.0f, 50.0f);
      i++;
    }
  }
  putU16("damper_timeout_s", cfg.damper_timeout_s, 5, 300);
  putU8("mode", cfg.mode, 0, 2);
  putU8("auto_fan_speed", cfg.auto_fan_speed, 0, 100);
  putFloat("heat_min_temp", cfg.heat_min_temp, -30.0f, 50.0f);
  putFloat("supply_setpoint", cfg.supply_setpoint, -30.0f, 50.0f);
  putFloat("hysteresis", cfg.hysteresis, 0.5f, 10.0f);
  putFloat("stage2_delta", cfg.stage2_delta, 0.5f, 20.0f);
  putFloat("overheat_limit", cfg.overheat_limit, 20.0f, 90.0f);
  putU16("fan_runon_s", cfg.fan_runon_s, 0, 600);
  putBool("service_bypass", cfg.service_bypass);
  putStr("ntp_server", cfg.ntp_server, sizeof(cfg.ntp_server));
  putU16("ntp_interval_min", cfg.ntp_interval_min, 1, 1440);
  putStr("timezone", cfg.timezone, sizeof(cfg.timezone));
  putBool("syslog_enabled", cfg.syslog_enabled);
  putStr("syslog_ip", cfg.syslog_ip, sizeof(cfg.syslog_ip));
  putU16("syslog_port", cfg.syslog_port, 1, 65535);
  putU8("log_level", cfg.log_level, 0, 1);
  putBool("serial_debug", cfg.serial_debug);
  putBool("mqtt_enabled", cfg.mqtt_enabled);
  putStr("mqtt_server", cfg.mqtt_server, sizeof(cfg.mqtt_server));
  putU16("mqtt_port", cfg.mqtt_port, 1, 65535);
  putStr("mqtt_user", cfg.mqtt_user, sizeof(cfg.mqtt_user));
  putStr("mqtt_pass", cfg.mqtt_pass, sizeof(cfg.mqtt_pass));
  putStr("mqtt_topic", cfg.mqtt_topic, sizeof(cfg.mqtt_topic));
  putStr("mqtt_discovery", cfg.mqtt_discovery, sizeof(cfg.mqtt_discovery));
  putU16("mqtt_interval_s", cfg.mqtt_interval_s, 60, 3600);
  putBool("gotify_enabled", cfg.gotify_enabled);
  putStr("gotify_server", cfg.gotify_server, sizeof(cfg.gotify_server));
  putU16("gotify_port", cfg.gotify_port, 1, 65535);
  putStr("gotify_token", cfg.gotify_token, sizeof(cfg.gotify_token));
  putBool("notify_alarms", cfg.notify_alarms);
  putBool("notify_mode", cfg.notify_mode);
  putBool("notify_heat", cfg.notify_heat);
  putBool("notify_damper", cfg.notify_damper);
  putBool("notify_boot", cfg.notify_boot);
  putBool("notify_net", cfg.notify_net);

  bool rebootNeeded =
      strcmp(oldSsid, cfg.wifi_ssid) != 0 || strcmp(oldPass, cfg.wifi_pass) != 0 ||
      strcmp(oldHost, cfg.hostname) != 0 || strcmp(oldApSsid, cfg.ap_ssid) != 0 ||
      strcmp(oldApPass, cfg.ap_pass) != 0;
  settingsUnlock();

  // привязки датчиков (вне блокировки — settingsSetBind логируется сам)
  if (doc["binds"].is<JsonArray>()) {
    uint8_t newRom[MAX_SENSORS][8] = {{0}};
    uint8_t newRole[MAX_SENSORS] = {0};
    uint8_t n = 0;
    for (JsonObject b : doc["binds"].as<JsonArray>()) {
      if (n >= MAX_SENSORS) break;
      const char* hex = b["rom"] | "";
      if (strlen(hex) != 16) continue;
      bool good = true;
      for (int j = 0; j < 8; j++) {
        unsigned v;
        if (sscanf(hex + 2 * j, "%2x", &v) != 1) { good = false; break; }
        newRom[n][j] = (uint8_t)v;
      }
      if (!good) continue;
      newRole[n] = (uint8_t)constrain((int)(b["role"] | 0), 0, 3);
      n++;
    }
    for (int i = 0; i < MAX_SENSORS; i++)
      if (i < n) settingsSetBind((uint8_t)i, newRom[i], newRole[i]);
      else settingsSetBind((uint8_t)i, newRom[i], 0);   // лишние слоты освобождаем
  }

  settingsSave();
  timeSyncApply();
  LOGI("Настройки сохранены%s", rebootNeeded ? " (нужна перезагрузка)" : "");

  JsonDocument resp;
  resp["success"] = true;
  resp["reboot_needed"] = rebootNeeded;
  String out;
  serializeJson(resp, out);
  server.send(200, "application/json", out);
}

// ======================================================
//  КОМАНДЫ
// ======================================================
// API управления: галочка + токен X-API-Key. Чтение (GET) открыто всегда.
static bool apiControlGuard() {
  bool enabled;
  char token[33];
  settingsLock();
  enabled = cfg.api_control_enabled;
  strlcpy(token, cfg.api_token, sizeof(token));
  settingsUnlock();
  if (!enabled) {
    server.send(403, "application/json", "{\"success\":false,\"error\":\"API управления отключён в настройках\"}");
    return false;
  }
  if (token[0] && server.header("X-API-Key") != token) {
    server.send(401, "application/json", "{\"success\":false,\"error\":\"требуется токен X-API-Key\"}");
    return false;
  }
  return true;
}

static void handleCmd() {
  if (!apiControlGuard()) return;
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, server.arg("plain"));
  if (err) {
    server.send(400, "application/json", "{\"success\":false}");
    return;
  }
  const char* cmd = doc["cmd"] | "";

  if (strcmp(cmd, "fan") == 0) {
    int speed = doc["speed"] | 0;
    bool ok = automationFanRequest(speed);
    server.send(200, "application/json", ok ? "{\"success\":true}" : "{\"success\":false,\"error\":\"mode\"}");
  } else if (strcmp(cmd, "mode") == 0) {
    int m = doc["mode"] | -1;
    automationSetMode((uint8_t)m);
    server.send(200, "application/json", "{\"success\":true}");
  } else if (strcmp(cmd, "damper") == 0) {
    bool open = doc["open"] | false;
    bool ok = automationDamperRequest(open);
    server.send(200, "application/json", ok ? "{\"success\":true}" : "{\"success\":false,\"error\":\"mode\"}");
  } else if (strcmp(cmd, "heat") == 0) {
    int stages = doc["stages"] | 0;
    bool ok = automationHeatRequest((uint8_t)stages);
    server.send(200, "application/json", ok ? "{\"success\":true}" : "{\"success\":false,\"error\":\"mode\"}");
  } else if (strcmp(cmd, "relay") == 0) {
    int idx = doc["idx"] | -1;
    bool on = doc["on"] | false;
    uint8_t mode, role = RELAY_UNUSED;
    settingsLock();
    mode = cfg.mode;
    if (idx >= 0 && idx < RELAY_COUNT) role = cfg.relay_role[idx];
    settingsUnlock();
    if (mode == MODE_AUTO) {
      server.send(200, "application/json", "{\"success\":false,\"error\":\"mode AUTO\"}");
      return;
    }
    if (role == RELAY_DAMPER) {
      // реле клапана ведёт автоматика — прямая запись перезаписывается каждый тик
      bool ok = automationDamperRequest(on);
      server.send(200, "application/json", ok ? "{\"success\":true}" : "{\"success\":false,\"error\":\"mode\"}");
      return;
    }
    relaySet(idx, on);
    server.send(200, "application/json", "{\"success\":true}");
  } else if (strcmp(cmd, "setpoint") == 0) {
    float v = doc["value"] | 15.0f;
    settingsLock();
    cfg.supply_setpoint = constrain(v, -30.0f, 50.0f);
    settingsUnlock();
    settingsSave();
    server.send(200, "application/json", "{\"success\":true}");
  } else if (strcmp(cmd, "stats_reset") == 0) {
    statsResetHours();
    server.send(200, "application/json", "{\"success\":true}");
  } else if (strcmp(cmd, "gotify_test") == 0) {
    int code = gotifySendTest();
    JsonDocument resp;
    resp["success"] = (code == 200);
    resp["http"] = code;
    if (code != 200) {
      resp["error"] = code == -100 ? "сервер/токен не заданы (сохраните настройки)"
                    : code == -101 ? "нет Wi-Fi"
                    : code == -102 ? "неверный URL"
                    : code < 0 ? ("ошибка соединения (код " + String(code) + ", проверьте сервер/порт)").c_str()
                    : ("HTTP " + String(code)).c_str();
    }
    String out;
    serializeJson(resp, out);
    server.send(200, "application/json", out);
  } else if (strcmp(cmd, "theme") == 0) {
    int t = doc["theme"] | 0;
    settingsLock();
    cfg.ui_theme = constrain(t, 0, 3);
    settingsUnlock();
    settingsSave();
    server.send(200, "application/json", "{\"success\":true}");
  } else if (strcmp(cmd, "season") == 0) {
    int s = doc["season"] | -1;
    if (s < 0 || s > 2) {
      server.send(200, "application/json", "{\"success\":false,\"error\":\"season 0..2\"}");
    } else {
      automationSetSeason((uint8_t)s);
      server.send(200, "application/json", "{\"success\":true}");
    }
  } else if (strcmp(cmd, "reboot") == 0) {
    LOGW("Перезагрузка по команде из веб");
    automationFlushLast();
    server.send(200, "application/json", "{\"success\":true}");
    delay(500);
    ESP.restart();
  } else if (strcmp(cmd, "reset_reboots") == 0) {
    statsResetReboots();
    server.send(200, "application/json", "{\"success\":true}");
  } else if (strcmp(cmd, "update_check") == 0) {
    bool found = updateCheckNow();
    JsonDocument resp;
    resp["success"] = true;
    resp["available"] = found;
    resp["server"] = updateServerVersion();
    resp["build"] = updateServerBuild();
    String out;
    serializeJson(resp, out);
    server.send(200, "application/json", out);
  } else if (strcmp(cmd, "update_flash") == 0) {
    if (!updateAvailable() || !updateServerBuild()) {
      server.send(200, "application/json", "{\"success\":false,\"error\":\"нет новой версии — сначала проверка\"}");
    } else {
      server.send(200, "application/json", "{\"success\":true,\"message\":\"загрузка прошивки с сервера\"}");
      delay(300);
      if (!updateFlashFromServer()) {
        LOGE("Обновление с сервера не удалось");
      }
    }
  } else if (strcmp(cmd, "factory_reset") == 0) {
    LOGW("Сброс настроек к заводским");
    settingsFactoryReset();
    server.send(200, "application/json", "{\"success\":true}");
    delay(500);
    ESP.restart();
  } else {
    server.send(400, "application/json", "{\"success\":false,\"error\":\"unknown cmd\"}");
  }
}

// ======================================================
//  СТРАНИЦЫ
// ======================================================
static void servePage(const char* page) {
  uint8_t theme;
  settingsLock();
  theme = cfg.ui_theme;
  settingsUnlock();
  String html = FPSTR(page);
  if (theme == 1) {
    html.replace("__THEME__", "terminal");
    html.replace("__TERMINAL_CSS__", FPSTR(TERMINAL_CSS));
  } else if (theme == 2) {
    html.replace("__THEME__", "light");
    html.replace("__TERMINAL_CSS__", FPSTR(LIGHT_CSS));
  } else if (theme == 3) {
    html.replace("__THEME__", "dark");
    html.replace("__TERMINAL_CSS__", FPSTR(DARK_CSS));
  } else {
    html.replace("__THEME__", "");
    html.replace("__TERMINAL_CSS__", "");
  }
  html.replace("__IP__", wifiConnected() ? WiFi.localIP().toString() : WiFi.softAPIP().toString());
  server.send(200, "text/html", html);
}

static void handleRoot() { servePage(DASHBOARD_HTML); }
static void handleSettingsPage() { servePage(SETTINGS_HTML); }
static void handleLogPage() { servePage(LOG_HTML); }

void webInit() {
  static const char* headerKeys[] = {"X-API-Key"};
  server.collectHeaders(headerKeys, 1);
  server.on("/", handleRoot);
  server.on("/settings", handleSettingsPage);
  server.on("/log", handleLogPage);
  server.on("/api/status", handleStatus);
  server.on("/api/history", handleHistory);
  server.on("/api/log", handleLog);
  server.on("/api/settings", HTTP_GET, handleSettingsGet);
  server.on("/api/settings", HTTP_POST, handleSettingsPost);
  server.on("/api/cmd", HTTP_POST, handleCmd);
  otaRegisterRoutes(server);
}

static bool webStarted = false;

void webTick() {
  bool on;
  settingsLock();
  on = cfg.web_enabled;
  settingsUnlock();
  if (on && !webStarted) {
    server.begin();
    webStarted = true;
    LOGI("Веб-сервер запущен");
  } else if (!on && webStarted) {
    server.stop();
    webStarted = false;
    LOGW("Веб-сервер остановлен (выключен в настройках; включить: LCD «Web» или MQTT cmd/web ON)");
  }
  if (webStarted) server.handleClient();
}