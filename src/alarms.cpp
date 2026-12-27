#include "alarms.h"
#include "settings.h"
#include "stats.h"
#include "sensors.h"
#include "damper.h"
#include "automation.h"
#include "update_check.h"
#include "wifi_manager.h"
#include "mqtt_ha.h"
#include "timesync.h"
#include <stdio.h>
#include <stdarg.h>

static int add(AlarmItem* out, int n, int maxItems, uint8_t code, bool blocking, uint8_t arg, const char* fmt, ...) {
  if (n >= maxItems) return n;
  AlarmItem& a = out[n];
  a.code = code;
  a.blocking = blocking;
  a.arg = arg;
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(a.text, sizeof(a.text), fmt, ap);
  va_end(ap);
  return n + 1;
}

int alarmsCollect(AlarmItem* out, int maxItems) {
  int n = 0;

  uint8_t mode;
  bool sensorsOn, gotifyOn;
  char gotifyServer[64], gotifyToken[64];
  settingsLock();
  mode = cfg.mode;
  sensorsOn = cfg.sensors_enabled;
  gotifyOn = cfg.gotify_enabled;
  strlcpy(gotifyServer, cfg.gotify_server, sizeof(gotifyServer));
  strlcpy(gotifyToken, cfg.gotify_token, sizeof(gotifyToken));
  settingsUnlock();

  // --- блокирующие ---
  if (damperGetState() == DAMPER_FAULT) {
    n = add(out, n, maxItems, AL_DAMPER_FAULT, true, 0, "Клапан: АВАРИЯ (концевики/таймаут)");
  }
  if (automationOverheat()) {
    n = add(out, n, maxItems, AL_OVERHEAT, true, 0, "ПЕРЕГРЕВ выхода — нагрев отключён");
  }
  if (automationFreeze()) {
    n = add(out, n, maxItems, AL_FREEZE, true, 0, "ЗАМОРАЖИВАНИЕ: выход ниже порога — нагрев отключён");
  }
  if (automationStuck()) {
    n = add(out, n, maxItems, AL_HEAT_STUCK, true, 0, "ЗАЛИПЛО РЕЛЕ НАГРЕВА: выход растёт при выключенном нагреве — обдув 100%");
  }
  const char* block = automationHeatBlockReason();
  if (block && (automationHeatRequested() > 0 || mode == MODE_AUTO)) {
    n = add(out, n, maxItems, AL_HEAT_BLOCK, true, 0, "Нагрев заблокирован: %s", block);
  }

  // --- предупреждения ---
  if (sensorsOn) {
    if (sensorCount() == 0) {
      n = add(out, n, maxItems, AL_SENSORS_NONE, false, 0, "Датчики температуры не найдены");
    }
    for (int i = 0; i < sensorCount(); i++) {
      if (!sensorPresent(i)) {
        n = add(out, n, maxItems, AL_SENSOR_LOST, false, (uint8_t)(i + 1), "Датчик %d: нет показаний", i + 1);
      }
    }
  }
  if (!wifiConnected()) {
    if (wifiIsAP()) n = add(out, n, maxItems, AL_WIFI_AP, false, 0, "Wi-Fi: точка доступа (настройка сети)");
    else n = add(out, n, maxItems, AL_WIFI_DOWN, false, 0, "Wi-Fi: нет соединения");
  }
  if (mqttEnabled() && !mqttConnected()) {
    n = add(out, n, maxItems, AL_MQTT_DOWN, false, 0, "MQTT: нет связи с брокером");
  }
  if (millis() > 60000 && !timeSynced()) {
    n = add(out, n, maxItems, AL_NTP_NONE, false, 0, "NTP: время не синхронизировано");
  }
  if (gotifyOn && (!gotifyServer[0] || !gotifyToken[0])) {
    n = add(out, n, maxItems, AL_GOTIFY_CFG, false, 0, "Gotify: не задан сервер/токен");
  }
  if (statsFilterDue()) {
    n = add(out, n, maxItems, AL_FILTER, false, 0, "Замена фильтра: наработка %.0f ч (сброс в настройках)", statsFanHours());
  }
  if (automationVregHot()) {
    n = add(out, n, maxItems, AL_VREG_HOT, false, 0, "Перегрев стабилизатора — проверьте обдув блока");
  }
  if (updateAvailable()) {
    n = add(out, n, maxItems, AL_UPDATE, false, 0, "Доступна прошивка %s — установка в разделе Обновления", updateServerVersion());
  }

  return n;
}

const char* alarmLcdText(const AlarmItem& a) {
  static char buf[20];
  switch (a.code) {
    case AL_DAMPER_FAULT: return "DAMPER FAULT";
    case AL_OVERHEAT:     return "OVERHEAT!";
    case AL_HEAT_BLOCK:   return "HEAT BLOCKED";
    case AL_FREEZE:       return "FREEZE RISK";
    case AL_HEAT_STUCK:   return "RELAY STUCK!";
    case AL_SENSORS_NONE: return "NO SENSORS";
    case AL_SENSOR_LOST:
      snprintf(buf, sizeof(buf), "SENSOR %u LOST", a.arg);
      return buf;
    case AL_WIFI_AP:      return "WIFI AP MODE";
    case AL_WIFI_DOWN:    return "WIFI DOWN";
    case AL_MQTT_DOWN:    return "MQTT DOWN";
    case AL_NTP_NONE:     return "NTP NO SYNC";
    case AL_GOTIFY_CFG:   return "GOTIFY NO CFG";
    case AL_FILTER:       return "FILTER SERVICE";
    case AL_VREG_HOT:     return "VREG HOT";
    case AL_UPDATE:       return "FW UPDATE";
    default:              return "ERROR";
  }
}