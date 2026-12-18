#include "automation.h"
#include "settings.h"
#include "logger.h"
#include "sensors.h"
#include "relays.h"
#include "fan.h"
#include "damper.h"
#include "heater.h"
#include "gotify.h"
#include <Preferences.h>
#include <string.h>
#include <time.h>
#include "timesync.h"

static uint8_t mode = MODE_MANUAL;
static int fanReq = 0;
static bool damperReq = false;
static uint8_t heatReq = 0;

// последнее ручное состояние для восстановления после перезагрузки
struct LastState { int fan; bool damper; uint8_t heat; };
static bool lastDirty = false;
static unsigned long lastChange = 0;

static void markDirty() { lastDirty = true; lastChange = millis(); }

static bool overheatLatch = false;
static unsigned long runonUntil = 0;
static bool heatWasOn = false;
static bool heatEnabled = false;   // защёлка порога начала нагрева (AUTO)
static const char* blockReason = nullptr;

static bool forceHeat = false;       // climate «heat»: нагрев в AUTO без стартового порога
static int lastSchedIdx = -1;
static bool schedSpActive = false;
static float schedSp = 15.0f;

static bool freezeLatch = false;
static bool stuckLatch = false;
static float stuckLatchTemp = 0;
static float stuckBuf[10];         // выход за последние 5 мин (шаг 30 с) при выключенном нагреве
static uint8_t stuckN = 0, stuckIdx = 0;
static unsigned long lastStuckSample = 0;

void automationInit() {
  bool restore;
  settingsLock();
  mode = cfg.mode;
  restore = cfg.restore_state;
  settingsUnlock();
  damperInit();
  heaterInit();
  if (restore && mode == MODE_MANUAL) {
    LastState last;
    memset(&last, 0, sizeof(last));
    Preferences p;
    p.begin("vent", true);
    size_t len = p.getBytes("last", &last, sizeof(last));
    p.end();
    if (len == sizeof(last)) {
      fanReq = constrain(last.fan, 0, 100);
      damperReq = last.damper;
      heatReq = last.heat > 2 ? 2 : last.heat;
      LOGI("Восстановлено состояние: fan=%d%% клапан=%s нагрев=%u",
           fanReq, damperReq ? "откр" : "закр", heatReq);
    }
  }
  LOGI("Автоматика: режим %s", modeName(mode));
}

void automationSetMode(uint8_t m) {
  if (m > MODE_AUTO) return;
  if (m == mode) return;
  mode = m;
  settingsLock();
  cfg.mode = m;
  settingsUnlock();
  settingsSave();
  LOGI("Режим: %s", modeName(mode));
  gotifyNotify(NOTIFY_MODE, 4, "Режим", "Режим изменён: %s", modeName(mode));
}

bool automationFanRequest(int percent) {
  if (mode == MODE_OFF) return false;
  if (mode == MODE_AUTO) return false;
  fanReq = constrain(percent, 0, 100);
  markDirty();
  return true;
}

bool automationDamperRequest(bool open) {
  if (mode == MODE_OFF) return false;
  if (mode == MODE_AUTO) return false;
  damperReq = open;
  markDirty();
  return true;
}

bool automationHeatRequest(uint8_t stages) {
  if (mode == MODE_OFF) return false;
  if (mode == MODE_AUTO) return false;
  heatReq = stages > 2 ? 2 : stages;
  markDirty();
  if (heatReq > 0 && blockReason) {
    LOGW("Нагрев заблокирован: %s", blockReason);
  }
  return true;
}

uint8_t automationHeatRequested() { return heatReq; }
const char* automationHeatBlockReason() { return blockReason; }
bool automationOverheat() { return overheatLatch; }
bool automationRunon() { return fanGet() > 0 && millis() < runonUntil; }
bool automationFreeze() { return freezeLatch; }
bool automationStuck() { return stuckLatch; }
void automationForceHeat(bool on) { forceHeat = on; }
bool automationForceHeatOn() { return forceHeat; }

void automationFlushLast() {
  if (!lastDirty) return;
  lastDirty = false;
  LastState last;
  memset(&last, 0, sizeof(last));
  last.fan = fanReq;
  last.damper = damperReq;
  last.heat = heatReq;
  Preferences p;
  p.begin("vent", false);
  p.putBytes("last", &last, sizeof(last));
  p.end();
}

// AUTO: две ступени с гистерезисом по температуре притока
static uint8_t autoHeatStages(float t, float sp, float hyst, float d2, uint8_t cur) {
  uint8_t s1 = (cur >= 1) ? 1 : 0;
  uint8_t s2 = (cur >= 2) ? 1 : 0;
  if (t <= sp - hyst - d2) { s1 = 1; s2 = 1; }
  else if (t <= sp - hyst) { s1 = 1; }
  else if (t >= sp)        { s1 = 0; s2 = 0; }
  else if (t >= sp - hyst) { s2 = 0; }
  return s2 ? 2 : (s1 ? 1 : 0);
}

void automationTick() {
  damperTick();

  bool bypass, weatherOn, schedOn;
  float sp, hyst, d2, overheatLimit, heatMinTemp, weatherK;
  uint8_t autoFan, limitsMode;
  uint16_t runonS;
  SchedEntry schedCopy[SCHED_MAX];
  settingsLock();
  bypass = cfg.service_bypass;
  weatherOn = cfg.weather_enabled;
  weatherK = cfg.weather_k;
  schedOn = cfg.sched_enabled;
  memcpy(schedCopy, cfg.sched, sizeof(schedCopy));
  heatMinTemp = cfg.heat_min_temp;
  sp = cfg.supply_setpoint;
  hyst = cfg.hysteresis;
  d2 = cfg.stage2_delta;
  overheatLimit = cfg.overheat_limit;
  autoFan = cfg.auto_fan_speed;
  limitsMode = cfg.limits_mode;
  runonS = cfg.fan_runon_s;
  settingsUnlock();

  int supplyIdx = sensorIndexByRole(SENSOR_SUPPLY);
  int outletIdx = sensorIndexByRole(SENSOR_OUTLET);
  bool supplyOk = supplyIdx >= 0 && sensorPresent(supplyIdx);
  bool outletOk = outletIdx >= 0 && sensorPresent(outletIdx);

  // Перегрев выхода (защёлка, сброс при остывании на 2°)
  if (outletOk) {
    float to = sensorTemp(outletIdx);
    if (to > overheatLimit && !overheatLatch) {
      overheatLatch = true;
      LOGE("ПЕРЕГРЕВ выхода: %.1f > %.1f", to, overheatLimit);
      gotifyNotify(NOTIFY_ALARMS, 7, "ПЕРЕГРЕВ", "Температура выхода %.1f°C выше предела %.1f°C — нагрев отключён", to, overheatLimit);
    } else if (overheatLatch && to < overheatLimit - 2.0f) {
      overheatLatch = false;
      LOGI("Перегрев снят: %.1f", to);
      gotifyNotify(NOTIFY_ALARMS, 5, "Перегрев снят", "Температура выхода %.1f°C", to);
    }
  }

  // Защита от замораживания выхода (защёлка, сброс при +2° выше порога)
  bool freezeOn;
  float freezeLimit;
  settingsLock();
  freezeOn = cfg.freeze_enabled;
  freezeLimit = cfg.freeze_limit;
  settingsUnlock();
  if (freezeOn && outletOk) {
    float to = sensorTemp(outletIdx);
    if (to < freezeLimit && !freezeLatch) {
      freezeLatch = true;
      LOGE("ЗАМОРАЖИВАНИЕ: выход %.1f < %.1f", to, freezeLimit);
      gotifyNotify(NOTIFY_ALARMS, 7, "Замораживание",
                   "Температура выхода %.1f°C ниже порога %.1f°C — нагрев отключён", to, freezeLimit);
    } else if (freezeLatch && to > freezeLimit + 2.0f) {
      freezeLatch = false;
      LOGI("Замораживание снято: %.1f", to);
      gotifyNotify(NOTIFY_ALARMS, 5, "Замораживание снято", "Температура выхода %.1f°C", to);
    }
  }

  // Залипшее реле нагрева: нагрев выключен, а выход растёт >3°C за 5 мин
  bool stuckOn;
  settingsLock();
  stuckOn = cfg.stuck_detect_enabled;
  settingsUnlock();
  if (stuckOn && outletOk && heaterGet() == 0 && !stuckLatch) {
    if (millis() - lastStuckSample >= 30000) {
      lastStuckSample = millis();
      float to = sensorTemp(outletIdx);
      stuckBuf[stuckIdx] = to;
      stuckIdx = (stuckIdx + 1) % 10;
      if (stuckN < 10) stuckN++;
      if (stuckN == 10 && to - stuckBuf[stuckIdx] > 3.0f) {
        stuckLatch = true;
        stuckLatchTemp = to;
        LOGE("ЗАЛИПЛО РЕЛЕ НАГРЕВА: выход +%.1f°C за 5 мин при выключенном нагреве", to - stuckBuf[stuckIdx]);
        gotifyNotify(NOTIFY_ALARMS, 7, "Залипло реле нагрева",
                     "Выход %.1f°C растёт при выключенном нагреве — обдув 100%%", to);
      }
    }
  } else if (heaterGet() > 0 || !outletOk) {
    stuckN = 0;
    stuckIdx = 0;
  }
  if (stuckLatch && outletOk && sensorTemp(outletIdx) < stuckLatchTemp - 3.0f) {
    stuckLatch = false;
    LOGI("Залипание снято: выход остыл");
    gotifyNotify(NOTIFY_ALARMS, 5, "Залипание снято", "Температура выхода снизилась");
  }

  // Расписание: режим/уставка применяются при смене активного окна,
  // между сменами ручное управление работает
  int activeIdx = -1;
  if (schedOn && timeSynced()) {
    time_t now = time(nullptr);
    struct tm tmv;
    localtime_r(&now, &tmv);
    int wd = (tmv.tm_wday + 6) % 7;   // бит0 = Пн
    int nowMin = tmv.tm_hour * 60 + tmv.tm_min;
    for (int i = 0; i < SCHED_MAX; i++) {
      const SchedEntry& e = schedCopy[i];
      if ((e.days & (1 << wd)) && e.startMin < e.endMin &&
          nowMin >= e.startMin && nowMin < e.endMin) { activeIdx = i; break; }
    }
  }
  if (activeIdx != lastSchedIdx) {
    lastSchedIdx = activeIdx;
    if (activeIdx >= 0) {
      const SchedEntry& e = schedCopy[activeIdx];
      schedSp = e.setpoint;
      schedSpActive = (e.mode == MODE_AUTO);
      automationSetMode(e.mode);
      LOGI("Расписание: окно %d, режим %s, уставка %.1f", activeIdx + 1, modeName(e.mode), e.setpoint);
    } else {
      schedSpActive = false;
    }
  }

  // Целевые значения по режиму
  int fanTarget;
  bool damperTarget;
  uint8_t heatTarget;
  if (mode == MODE_AUTO) {
    fanTarget = autoFan;
    damperTarget = autoFan > 0;
    heatTarget = 0;
    if (supplyOk) {
      float t = sensorTemp(supplyIdx);
      float spBase = schedSpActive ? schedSp : sp;
      // погодозависимая уставка: чем холоднее приток, тем выше цель
      float spEff = weatherOn ? constrain(spBase + weatherK * (spBase - t), spBase - 10.0f, spBase + 15.0f) : spBase;
      // порог начала нагрева: стартуем ниже heat_min_temp, держим до уставки
      if (t <= heatMinTemp || forceHeat) heatEnabled = true;
      if (t >= spEff) heatEnabled = false;
      if (heatEnabled) heatTarget = autoHeatStages(t, spEff, hyst, d2, heaterGet());
    }
  } else if (mode == MODE_MANUAL) {
    fanTarget = fanReq;
    damperTarget = damperReq;
    heatTarget = heatReq;
  } else {
    fanTarget = 0;
    damperTarget = false;
    heatTarget = 0;
  }

  // Супервизор безопасности (кроме сервисного обхода);
  // залипание и заморозка действуют всегда — это отказы оборудования
  blockReason = nullptr;
  if (stuckLatch)                      blockReason = "Залипло реле нагрева";
  else if (freezeLatch)                blockReason = "Замораживание выхода";
  else if (!bypass) {
    if (overheatLatch)                 blockReason = "Перегрев выхода";
    else if (!supplyOk)                blockReason = "Нет датчика притока";
    else if (!outletOk)                blockReason = "Нет датчика выхода";
    else if (fanGet() <= 0)            blockReason = "Нет обдува";
    else if (limitsMode == LIMITS_AUTO && damperGetState() != DAMPER_OPEN)
                                       blockReason = "Клапан не открыт";
  }
  if (blockReason && heatTarget > 0) heatTarget = 0;

  // Выбег вентилятора после отключения нагрева
  if (heaterGet() > 0) heatWasOn = true;
  if (heaterGet() == 0 && heatWasOn && fanGet() > 0) {
    runonUntil = millis() + (unsigned long)runonS * 1000UL;
    heatWasOn = false;
    if (runonS > 0) LOGI("Выбег вентилятора: %u с", runonS);
  }
  if (fanGet() > 0 && millis() < runonUntil && fanTarget < 30) fanTarget = 30;
  if (stuckLatch) fanTarget = 100;   // продувка при залипшем реле

  // Применение (вентилятор первым — обдув до нагрева)
  if (fanTarget != fanGet()) fanSet(fanTarget);
  int damperIdx = relayIndexByRole(RELAY_DAMPER);
  if (damperIdx >= 0 && damperTarget != relayGet(damperIdx)) damperRequest(damperTarget);
  heaterSet(heatTarget);

  // сохранение последнего состояния (дебаунс 5 с, отдельный NVS-ключ)
  if (lastDirty && millis() - lastChange > 5000) {
    lastDirty = false;
    LastState last;
    memset(&last, 0, sizeof(last));
    last.fan = fanReq;
    last.damper = damperReq;
    last.heat = heatReq;
    Preferences p;
    p.begin("vent", false);
    p.putBytes("last", &last, sizeof(last));
    p.end();
  }
}