#include "mqtt_ha.h"
#include "settings.h"
#include "pins.h"
#include "logger.h"
#include "sensors.h"
#include "relays.h"
#include "fan.h"
#include "damper.h"
#include "heater.h"
#include "automation.h"
#include "gotify.h"
#include "stats.h"
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

#ifndef FW_VERSION
#define FW_VERSION "dev"
#endif

static WiFiClient wifiClient;
static PubSubClient mqtt(wifiClient);

struct MqttCfg {
  bool enabled;
  char server[64];
  uint16_t port;
  char user[32];
  char pass[64];
  char topic[32];
  char discovery[32];
  uint16_t interval_s;
};

static MqttCfg mc;
static char stateTopic[64];
static char availTopic[64];
static char cmdTopic[64];
static unsigned long lastPublish = 0;
static unsigned long lastReconnect = 0;
static unsigned long lastCfgCheck = 0;
static bool wantReboot = false;
static bool wasConnected = false;
static bool failLogged = false;

static void buildTopics() {
  snprintf(stateTopic, sizeof(stateTopic), "%s/state", mc.topic);
  snprintf(availTopic, sizeof(availTopic), "%s/availability", mc.topic);
  snprintf(cmdTopic, sizeof(cmdTopic), "%s/cmd/#", mc.topic);
}

static void loadCfg(MqttCfg& dst) {
  memset(&dst, 0, sizeof(dst));   // обнуляем padding: memcmp иначе ловит мусор стека
  settingsLock();
  dst.enabled = cfg.mqtt_enabled;
  strlcpy(dst.server, cfg.mqtt_server, sizeof(dst.server));
  dst.port = cfg.mqtt_port;
  strlcpy(dst.user, cfg.mqtt_user, sizeof(dst.user));
  strlcpy(dst.pass, cfg.mqtt_pass, sizeof(dst.pass));
  strlcpy(dst.topic, cfg.mqtt_topic, sizeof(dst.topic));
  strlcpy(dst.discovery, cfg.mqtt_discovery, sizeof(dst.discovery));
  dst.interval_s = cfg.mqtt_interval_s < 60 ? 60 : cfg.mqtt_interval_s;
  settingsUnlock();
}

// снапшот управляемых состояний: любое изменение -> немедленная публикация
#pragma pack(push, 1)
struct Snap {
  int fan;
  uint8_t heat;
  uint8_t damperState;
  uint8_t mode;
  bool relays[RELAY_COUNT];
  bool overheat;
  bool runon;
  bool freeze;
  bool stuck;
  bool filter;
  bool force;
  float setpoint;
  bool web;
  bool heatBlocked;
  bool winter;
  bool purge;
  bool outletHold;
  bool vregHot;
};
#pragma pack(pop)
static Snap lastSnap;
static bool haveSnap = false;

static void fillSnap(Snap& s) {
  memset(&s, 0, sizeof(s));
  s.fan = fanGet();
  s.heat = heaterGet();
  s.damperState = (uint8_t)damperGetState();
  settingsLock();
  s.mode = cfg.mode;
  settingsUnlock();
  for (int i = 0; i < RELAY_COUNT; i++) s.relays[i] = relayGet(i);
  s.overheat = automationOverheat();
  s.runon = automationRunon();
  s.freeze = automationFreeze();
  s.stuck = automationStuck();
  s.filter = statsFilterDue();
  s.force = automationForceHeatOn();
  s.heatBlocked = automationHeatBlockReason() != nullptr;
  s.winter = automationWinterActive();
  s.purge = automationPurgeActive();
  s.outletHold = automationOutletHold();
  s.vregHot = automationVregHot();
  settingsLock();
  s.setpoint = cfg.supply_setpoint;
  s.web = cfg.web_enabled;
  settingsUnlock();
}

bool mqttConnected() { return mqtt.connected(); }
bool mqttEnabled() { return mc.enabled; }

// ======================================================
//  HOME ASSISTANT DISCOVERY
// ======================================================
static void addCommon(JsonDocument& doc, const char* uniq, const char* name) {
  doc["uniq_id"] = uniq;
  doc["name"] = name;
  doc["stat_t"] = stateTopic;
  doc["avty_t"] = availTopic;
  doc["pl_avail"] = "online";
  doc["pl_not_avail"] = "offline";
  // данные считаются устаревшими только после 3 пропущенных публикаций
  doc["exp_aft"] = (mc.interval_s < 60 ? 60 : mc.interval_s) * 3;
  JsonObject dev = doc["dev"].to<JsonObject>();
  JsonArray ids = dev["ids"].to<JsonArray>();
  ids.add("ventilation-control");
  dev["name"] = "Вентиляция";
  dev["mf"] = "DIY";
  dev["mdl"] = "ESP32-S3 Ventilation";
  dev["sw"] = FW_VERSION;
  dev["cu"] = String("http://") + WiFi.localIP().toString();
}

static void pubDisc(const char* component, const char* objId, JsonDocument& doc) {
  char topic[128];
  snprintf(topic, sizeof(topic), "%s/%s/vent_%s/config", mc.discovery, component, objId);
  String out;
  serializeJson(doc, out);
  mqtt.publish(topic, out.c_str(), true);
}

static void discSensor(const char* objId, const char* name, const char* valTpl,
                       const char* devCla, const char* unit, const char* icon) {
  JsonDocument d;
  char uniq[48];
  snprintf(uniq, sizeof(uniq), "vent_%s", objId);
  addCommon(d, uniq, name);
  d["val_tpl"] = valTpl;
  if (devCla) d["dev_cla"] = devCla;
  if (unit) d["unit_of_meas"] = unit;
  if (icon) d["ic"] = icon;
  pubDisc("sensor", objId, d);
}

static void discBinary(const char* objId, const char* name, const char* valTpl, const char* devCla) {
  JsonDocument d;
  char uniq[48];
  snprintf(uniq, sizeof(uniq), "vent_%s", objId);
  addCommon(d, uniq, name);
  d["val_tpl"] = valTpl;
  d["pl_on"] = "ON";
  d["pl_off"] = "OFF";
  if (devCla) d["dev_cla"] = devCla;
  pubDisc("binary_sensor", objId, d);
}

static void sendDiscovery() {
  discSensor("supply_temp", "Приток температура", "{{ value_json.supply_temp }}", "temperature", "°C", nullptr);
  discSensor("outlet_temp", "Выход температура", "{{ value_json.outlet_temp }}", "temperature", "°C", nullptr);
  discSensor("fan", "Вентилятор скорость", "{{ value_json.fan }}", nullptr, "%", "mdi:fan");
  // режим — только select (текстовый sensor-дубликат убран)
  discSensor("damper", "Клапан", "{{ value_json.damper_state }}", nullptr, nullptr, "mdi:valve");
  discSensor("heat", "Нагрев ступени", "{{ value_json.heat_stages }}", nullptr, nullptr, "mdi:radiator");
  discSensor("heat_blocked", "Нагрев блокировка", "{{ value_json.heat_blocked }}", nullptr, nullptr, "mdi:alert");
  discSensor("rssi", "Wi-Fi RSSI", "{{ value_json.rssi }}", "signal_strength", "dBm", nullptr);
  discSensor("vreg_temp", "Стабилизатор температура", "{{ value_json.vreg_temp }}", "temperature", "°C", "mdi:chip");

  discBinary("damper_fault", "Клапан авария", "{{ value_json.damper_fault }}", "problem");
  discBinary("overheat", "Перегрев", "{{ value_json.overheat }}", "heat");
  discBinary("runon", "Выбег вентилятора", "{{ value_json.runon }}", "running");
  discBinary("freeze", "Замораживание выхода", "{{ value_json.freeze }}", "cold");
  discBinary("stuck", "Залипшее реле нагрева", "{{ value_json.stuck }}", "problem");
  discBinary("filter", "Замена фильтра", "{{ value_json.filter_due }}", "problem");
  discBinary("winter", "Зимний сезон", "{{ value_json.winter }}", nullptr);
  discBinary("purge", "Продувка нагревателя", "{{ value_json.purge }}", "running");
  discBinary("outlet_hold", "Нагрев приостановлен (выход нагрет)", "{{ value_json.outlet_hold }}", nullptr);
  discBinary("vreg_hot", "Перегрев стабилизатора", "{{ value_json.vreg_hot }}", "heat");

  { // number: скорость вентилятора
    JsonDocument d;
    addCommon(d, "vent_fan_speed", "Вентилятор уставка");
    d["cmd_t"] = String(mc.topic) + "/cmd/fan";
    d["val_tpl"] = "{{ value_json.fan }}";
    d["min"] = 0;
    d["max"] = 100;
    d["step"] = 5;
    d["unit_of_meas"] = "%";
    d["ic"] = "mdi:fan";
    pubDisc("number", "fan_speed", d);
  }
  { // select: режим
    JsonDocument d;
    addCommon(d, "vent_mode", "Режим");
    d["cmd_t"] = String(mc.topic) + "/cmd/mode";
    d["val_tpl"] = "{{ value_json.mode }}";
    JsonArray opts = d["options"].to<JsonArray>();
    opts.add("OFF");
    opts.add("MANUAL");
    opts.add("AUTO");
    d["ic"] = "mdi:hvac";
    pubDisc("select", "mode", d);
  }
  { // switch: клапан
    JsonDocument d;
    addCommon(d, "vent_damper", "Клапан");
    d["cmd_t"] = String(mc.topic) + "/cmd/damper";
    d["val_tpl"] = "{{ value_json.damper_relay }}";
    d["pl_on"] = "OPEN";
    d["pl_off"] = "CLOSE";
    d["ic"] = "mdi:valve";
    pubDisc("switch", "damper", d);
  }
  { // select: ступени нагрева
    JsonDocument d;
    addCommon(d, "vent_heat", "Нагрев ступень");
    d["cmd_t"] = String(mc.topic) + "/cmd/heat";
    d["val_tpl"] = "{{ value_json.heat_stages }}";
    JsonArray opts = d["options"].to<JsonArray>();
    opts.add("0");
    opts.add("1");
    opts.add("2");
    d["ic"] = "mdi:radiator";
    pubDisc("select", "heat", d);
  }
  { // switch: питание (вкл/выкл) — для функции on/off у яндексовских устройств
    JsonDocument d;
    addCommon(d, "vent_power", "Питание");
    d["cmd_t"] = String(mc.topic) + "/cmd/power";
    d["val_tpl"] = "{{ value_json.power }}";
    d["pl_on"] = "ON";
    d["pl_off"] = "OFF";
    d["ic"] = "mdi:power";
    pubDisc("switch", "power", d);
  }
  { // switch: веб-интерфейс и API
    JsonDocument d;
    addCommon(d, "vent_web", "Веб-интерфейс");
    d["cmd_t"] = String(mc.topic) + "/cmd/web";
    d["val_tpl"] = "{{ value_json.web_enabled }}";
    d["pl_on"] = "ON";
    d["pl_off"] = "OFF";
    d["ic"] = "mdi:web";
    pubDisc("switch", "web", d);
  }
  { // climate: термостат (off/auto/heat/fan_only)
    JsonDocument d;
    addCommon(d, "vent_climate", "Термостат вентиляции");
    JsonArray modes = d["modes"].to<JsonArray>();
    modes.add("off");
    modes.add("auto");
    modes.add("heat");
    modes.add("fan_only");
    d["mode_stat_t"] = stateTopic;
    d["mode_stat_tpl"] = "{{ value_json.climate_mode }}";
    d["mode_cmd_t"] = String(mc.topic) + "/cmd/climate_mode";
    d["temp_stat_t"] = stateTopic;
    d["temp_stat_tpl"] = "{{ value_json.supply_setpoint }}";
    d["temp_cmd_t"] = String(mc.topic) + "/cmd/setpoint";
    d["curr_temp_t"] = stateTopic;
    // в UI/Alice показываем выход; если он не опубликован — фолбэк на приток,
    // иначе yaha/HA теряет климат-сущность как невалидную
    d["curr_temp_tpl"] = "{% if value_json.outlet_temp is defined %}{{ value_json.outlet_temp }}"
                         "{% elif value_json.supply_temp is defined %}{{ value_json.supply_temp }}{% endif %}";
    d["min_temp"] = 5;
    d["max_temp"] = 35;
    d["temp_step"] = 0.5;
    d["act_t"] = stateTopic;
    d["act_tpl"] = "{{ value_json.climate_action }}";
    pubDisc("climate", "climate", d);
  }
  { // button: перезагрузка
    JsonDocument d;
    addCommon(d, "vent_reboot", "Перезагрузка");
    d["cmd_t"] = String(mc.topic) + "/cmd/reboot";
    d["pl_prs"] = "PRESS";
    d["dev_cla"] = "restart";
    pubDisc("button", "reboot", d);
  }
  // снятые с публикации сущности: пустой retained на config-топик = HA удалит их
  {
    String base = String(mc.discovery) + "/";
    const char* removed[] = {
      "sensor/vent_mode/config",               // текстовый дубликат режима
      "binary_sensor/vent_limit_open/config",  // концевики — достаточно «Клапан»
      "binary_sensor/vent_limit_closed/config",
    };
    for (const char* t : removed) mqtt.publish((base + t).c_str(), "", true);
  }
  LOGD("MQTT: discovery отправлен (%s/...)", mc.discovery);
}

// ======================================================
//  СОСТОЯНИЕ
// ======================================================
static const char* onOff(bool v) { return v ? "ON" : "OFF"; }

static void publishState() {
  JsonDocument d;
  int si = sensorIndexByRole(SENSOR_SUPPLY);
  int oi = sensorIndexByRole(SENSOR_OUTLET);
  int vi = sensorIndexByRole(SENSOR_VREG);
  if (si >= 0 && sensorPresent(si)) d["supply_temp"] = roundf(sensorTemp(si) * 10.0f) / 10.0f;
  if (oi >= 0 && sensorPresent(oi)) d["outlet_temp"] = roundf(sensorTemp(oi) * 10.0f) / 10.0f;
  if (vi >= 0 && sensorPresent(vi)) d["vreg_temp"] = roundf(sensorTemp(vi) * 10.0f) / 10.0f;
  d["winter"] = automationWinterActive() ? "ON" : "OFF";
  d["purge"] = automationPurgeActive() ? "ON" : "OFF";
  d["outlet_hold"] = automationOutletHold() ? "ON" : "OFF";
  d["vreg_hot"] = automationVregHot() ? "ON" : "OFF";

  uint8_t mode;
  float sp;
  settingsLock();
  mode = cfg.mode;
  sp = cfg.supply_setpoint;
  settingsUnlock();

  d["supply_setpoint"] = sp;
  d["web_enabled"] = onOff(cfg.web_enabled);
  d["power"] = onOff(mode != MODE_OFF);
  d["climate_mode"] = mode == MODE_OFF ? "off" : mode == MODE_MANUAL ? "fan_only" : (automationForceHeatOn() ? "heat" : "auto");
  d["climate_action"] = heaterGet() > 0 ? "heating" : (mode == MODE_OFF ? "off" : (fanGet() > 0 ? "fan" : "idle"));
  d["fan"] = fanGet();
  d["mode"] = modeName(mode);
  d["damper_state"] = damperStateName();
  int di = relayIndexByRole(RELAY_DAMPER);
  d["damper_relay"] = onOff(di >= 0 && relayGet(di));
  d["damper_fault"] = onOff(damperGetState() == DAMPER_FAULT);
  d["limit_open"] = onOff(damperLimitOpen());
  d["limit_closed"] = onOff(damperLimitClosed());
  d["heat_stages"] = heaterGet();
  const char* block = automationHeatBlockReason();
  d["heat_blocked"] = block ? block : "";
  d["overheat"] = onOff(automationOverheat());
  d["runon"] = onOff(automationRunon());
  d["freeze"] = onOff(automationFreeze());
  d["stuck"] = onOff(automationStuck());
  d["filter_due"] = onOff(statsFilterDue());
  d["rssi"] = WiFi.RSSI();
  d["uptime"] = millis() / 1000;
  d["ip"] = WiFi.localIP().toString();
  d["fw"] = FW_VERSION;

  String out;
  serializeJson(d, out);
  mqtt.publish(stateTopic, out.c_str(), false);
  lastPublish = millis();
  fillSnap(lastSnap);
  haveSnap = true;
}

// ======================================================
//  КОМАНДЫ ИЗ HOME ASSISTANT
// ======================================================
static void onCommand(char* topic, byte* payload, unsigned int len) {
  char msg[64];
  unsigned int n = len < sizeof(msg) - 1 ? len : sizeof(msg) - 1;
  memcpy(msg, payload, n);
  msg[n] = '\0';

  const char* suffix = strstr(topic, "/cmd/");
  if (!suffix) return;
  suffix += 5;

  LOGI("MQTT cmd: %s = %s", suffix, msg);

  if (strcmp(suffix, "fan") == 0) {
    automationFanRequest(atoi(msg));
  } else if (strcmp(suffix, "mode") == 0) {
    if (strcmp(msg, "OFF") == 0) automationSetMode(MODE_OFF);
    else if (strcmp(msg, "MANUAL") == 0) automationSetMode(MODE_MANUAL);
    else if (strcmp(msg, "AUTO") == 0) automationSetMode(MODE_AUTO);
  } else if (strcmp(suffix, "damper") == 0) {
    automationDamperRequest(strcmp(msg, "OPEN") == 0);
  } else if (strcmp(suffix, "heat") == 0) {
    automationHeatRequest((uint8_t)atoi(msg));
  } else if (strcmp(suffix, "web") == 0) {
    settingsLock();
    cfg.web_enabled = (strcmp(msg, "ON") == 0);
    settingsUnlock();
    settingsSave();
    LOGI("Веб-интерфейс: %s (MQTT)", cfg.web_enabled ? "включён" : "выключен");
  } else if (strcmp(suffix, "api_control") == 0) {
    settingsLock();
    cfg.api_control_enabled = (strcmp(msg, "ON") == 0);
    settingsUnlock();
    settingsSave();
    LOGI("API управления: %s (MQTT)", cfg.api_control_enabled ? "включён" : "выключен");
  } else if (strcmp(suffix, "climate_mode") == 0) {
    if (strcmp(msg, "off") == 0) { automationForceHeat(false); automationSetMode(MODE_OFF); }
    else if (strcmp(msg, "auto") == 0) { automationForceHeat(false); automationSetMode(MODE_AUTO); }
    else if (strcmp(msg, "heat") == 0) { automationSetMode(MODE_AUTO); automationForceHeat(true); }
    else if (strcmp(msg, "fan_only") == 0) { automationForceHeat(false); automationSetMode(MODE_MANUAL); }
  } else if (strcmp(suffix, "power") == 0) {
    // Вкл -> AUTO (разрешён только после выключения), Выкл -> OFF
    if (strcmp(msg, "ON") == 0) {
      uint8_t m;
      settingsLock();
      m = cfg.mode;
      settingsUnlock();
      automationForceHeat(false);
      if (m == MODE_OFF) automationSetMode(MODE_AUTO);
    } else if (strcmp(msg, "OFF") == 0) {
      automationForceHeat(false);
      automationSetMode(MODE_OFF);
    }
  } else if (strcmp(suffix, "setpoint") == 0) {
    settingsLock();
    cfg.supply_setpoint = constrain(atof(msg), -30.0f, 50.0f);
    settingsUnlock();
    settingsSave();
  } else if (strcmp(suffix, "reboot") == 0) {
    if (strcmp(msg, "PRESS") == 0) wantReboot = true;
  }
}

// ======================================================
//  ЖИЗНЕННЫЙ ЦИКЛ
// ======================================================
void mqttInit() {
  loadCfg(mc);
  buildTopics();
  mqtt.setBufferSize(2048);   // climate-конфиг с Jinja-шаблонами > 1024 — publish молча отклонялся
  mqtt.setCallback(onCommand);
  mqtt.setKeepAlive(30);
  LOGI("MQTT: %s:%u, топик '%s'%s", mc.server, mc.port, mc.topic, mc.enabled ? "" : " (выключен)");
}

void mqttTick() {
  // подхват изменений настроек на лету
  if (millis() - lastCfgCheck > 5000) {
    lastCfgCheck = millis();
    MqttCfg now;
    loadCfg(now);
    if (memcmp(&now, &mc, sizeof(mc)) != 0) {
      mc = now;
      buildTopics();
      if (mqtt.connected()) mqtt.disconnect();
      LOGD("MQTT: настройки изменены, переподключение");
    }
  }

  if (!mc.enabled) {
    if (mqtt.connected()) mqtt.disconnect();
    return;
  }
  if (!mc.server[0]) return;   // брокер не задан — ждём настройки через веб
  if (WiFi.status() != WL_CONNECTED) return;

  if (!mqtt.connected()) {
    if (wasConnected) {
      wasConnected = false;
      LOGW("MQTT: соединение потеряно, переподключение каждые 5 с");
      gotifyNotify(NOTIFY_NET, 5, "MQTT потерян", "Брокер %s:%u недоступен", mc.server, mc.port);
    }
    if (millis() - lastReconnect < 5000) return;
    lastReconnect = millis();
    mqtt.setServer(mc.server, mc.port);
    char clientId[40];
    snprintf(clientId, sizeof(clientId), "vent-%08X", (uint32_t)ESP.getEfuseMac());
    bool ok;
    if (mc.user[0]) {
      ok = mqtt.connect(clientId, mc.user, mc.pass, availTopic, 1, true, "offline");
    } else {
      ok = mqtt.connect(clientId, availTopic, 1, true, "offline");
    }
    if (ok) {
      LOGD("MQTT: подключено к %s:%u", mc.server, mc.port);
      gotifyNotify(NOTIFY_NET, 3, "MQTT подключен", "Брокер %s:%u", mc.server, mc.port);
      wasConnected = true;
      failLogged = false;
      mqtt.publish(availTopic, "online", true);
      mqtt.subscribe(cmdTopic);
      sendDiscovery();
      publishState();
    } else if (!failLogged) {
      LOGW("MQTT: ошибка подключения, rc=%d (повтор каждые 5 с)", mqtt.state());
      failLogged = true;
    }
    return;
  }

  mqtt.loop();

  if (wantReboot) {
    LOGW("MQTT: перезагрузка по команде");
    automationFlushLast();
    mqtt.publish(availTopic, "offline", true);
    mqtt.disconnect();
    delay(300);
    ESP.restart();
  }

  // периодика не чаще раза в минуту + мгновенно при любом изменении состояний
  Snap cur;
  fillSnap(cur);
  bool changed = haveSnap && memcmp(&cur, &lastSnap, sizeof(cur)) != 0;
  if ((changed && millis() - lastPublish > 500) ||
      millis() - lastPublish > (unsigned long)mc.interval_s * 1000UL) {
    publishState();
  }
}