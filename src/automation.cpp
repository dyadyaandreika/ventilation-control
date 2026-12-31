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

// суффикс температур для уведомлений: ", приток 12.3 / выход 45.6" (н/д если нет)
static void tempsShort(char* buf, size_t n) {
  int si = sensorIndexByRole(SENSOR_SUPPLY);
  int oi = sensorIndexByRole(SENSOR_OUTLET);
  char s[16], o[16];
  if (si >= 0 && sensorPresent(si)) snprintf(s, sizeof(s), "%.1f", sensorTemp(si));
  else snprintf(s, sizeof(s), "н/д");
  if (oi >= 0 && sensorPresent(oi)) snprintf(o, sizeof(o), "%.1f", sensorTemp(oi));
  else snprintf(o, sizeof(o), "н/д");
  snprintf(buf, n, ", приток %s / выход %s", s, o);
}

static bool overheatLatch = false;
static unsigned long runonUntil = 0;   // конец продувки нагревателя
static bool heatWasOn = false;
static bool purgePending = false;      // нагрев выключен — ждём завершения продувки
static unsigned long heatWarmUntil = 0; // окно «нагрев был включён недавно» для детекции залипания
static bool heatEnabled = false;   // защёлка порога начала нагрева (AUTO)
static const char* blockReason = nullptr;
static bool summerBlocked = false; // сезон: лето — нагрев запрещён

static bool forceHeat = false;       // climate «heat»: нагрев в AUTO без стартового порога
static int lastSchedIdx = -1;
static bool schedSpActive = false;
static float schedSp = 15.0f;

static bool curWinter = true;        // активный сезон (в т.ч. решение авто-режима)
static bool outletHold = false;      // динамический режим: выход в верхней полосе, нагрев ждать
// умная продувка
static float purgeBaseline = 0;      // выход в момент старта продувки
static unsigned long purgeStart = 0;
static bool purgeHot = false;        // нагрев реально грел (выход выше притока)
static bool vregHotLatch = false;    // перегрев стабилизатора
static bool freezeLatch = false;
static bool stuckLatch = false;
static float stuckLatchTemp = 0;
static float stuckBuf[10];         // выход за последние 5 мин (шаг 30 с) при выключенном нагреве
static uint8_t stuckN = 0, stuckIdx = 0;
static unsigned long lastStuckSample = 0;

void automationInit() {
  bool restore;
  settingsLock();
  restore = cfg.restore_state;
  curWinter = cfg.season_winter;
  // restore_state=выкл: стартуем в OFF, а не в прошлом режиме — «работа»
  // после перезагрузки не восстанавливается совсем (cfg.mode синхронизируем,
  // чтобы настройки/статус не показывали иллюзию включённого режима)
  mode = restore ? cfg.mode : MODE_OFF;
  if (!restore) cfg.mode = MODE_OFF;
  settingsUnlock();
  if (!restore) settingsSave();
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
  if (m != MODE_AUTO) forceHeat = false;
  // переход в MANUAL не должен останавливать систему: текущее состояние
  // (вентилятор, клапан, ступени) принимается как ручные запросы —
  // пользователь продолжает управлять тем, что уже работает
  if (m == MODE_MANUAL) {
    fanReq = fanGet();
    int di = relayIndexByRole(RELAY_DAMPER);
    damperReq = (di >= 0) ? relayGet(di) : (fanReq > 0);
    heatReq = heaterGet();
    markDirty();
  }
  mode = m;
  settingsLock();
  cfg.mode = m;
  settingsUnlock();
  settingsSave();
  LOGI("Режим: %s", modeName(mode));
  char tb[64];
  tempsShort(tb, sizeof(tb));
  gotifyNotify(NOTIFY_MODE, 4, "Режим", "Режим изменён: %s%s", modeName(mode), tb);
}

uint8_t automationHeatMax() {
  uint8_t n = 0;
  if (relayIndexByRole(RELAY_HEAT1) >= 0) n++;
  if (relayIndexByRole(RELAY_HEAT2) >= 0) n++;
  return n;
}

bool automationFanRequest(int percent) {
  if (mode == MODE_OFF) return false;
  if (mode == MODE_AUTO) return false;
  fanReq = constrain(percent, 0, 100);
  if (fanReq > 0) damperReq = true;   // вентилятор без открытого клапана нельзя — открываем вместе
  markDirty();
  return true;
}

bool automationDamperRequest(bool open) {
  if (mode == MODE_OFF) return false;
  if (mode == MODE_AUTO) return false;
  damperReq = open;
  if (!open) fanReq = 0;              // закрытие клапана останавливает вентилятор
  markDirty();
  return true;
}

bool automationHeatRequest(uint8_t stages) {
  if (mode == MODE_OFF) return false;
  if (mode == MODE_AUTO) return false;
  uint8_t mx = automationHeatMax();   // только реально назначенные ступени
  heatReq = stages > mx ? mx : stages;
  markDirty();
  if (heatReq > 0 && blockReason) {
    LOGW("Нагрев заблокирован: %s", blockReason);
  }
  return true;
}

void automationSetSeason(uint8_t season) {
  if (season > 2) return;
  settingsLock();
  cfg.season_mode = season;
  settingsUnlock();
  settingsSave();
  LOGI("Сезон: %s", season == 0 ? "авто" : (season == 1 ? "зима" : "лето"));
  gotifyNotify(NOTIFY_MODE, 4, "Сезон",
               "Сезонный режим: %s", season == 0 ? "авто" : (season == 1 ? "зима" : "лето"));
}

uint8_t automationHeatRequested() { return heatReq; }
const char* automationHeatBlockReason() { return blockReason; }
bool automationOverheat() { return overheatLatch; }
bool automationRunon() { return purgePending || (fanGet() > 0 && millis() < runonUntil); }
bool automationPurgeActive() { return purgePending; }
bool automationWinterActive() { return curWinter; }
bool automationOutletHold() { return outletHold; }
bool automationVregHot() { return vregHotLatch; }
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

  bool bypass, weatherOn, schedOn, winterStored, outCtl, smartPurge;
  float sp, hyst, d2, overheatLimit, heatMinTemp, weatherK, wOn, wOff, outMin, outMax, purgeDelta;
  uint8_t autoFan, limitsMode, seasonMode;
  uint16_t runonS, purgeSp;
  SchedEntry schedCopy[SCHED_MAX];
  settingsLock();
  seasonMode = cfg.season_mode;
  winterStored = cfg.season_winter;
  wOn = cfg.winter_on_temp;
  wOff = cfg.winter_off_temp;
  purgeSp = cfg.purge_fan_speed;
  if (purgeSp < 10) purgeSp = 10;
  outCtl = cfg.outlet_control_enabled;
  outMin = cfg.outlet_min_temp;
  outMax = cfg.outlet_max_temp;
  smartPurge = cfg.smart_purge_enabled;
  purgeDelta = cfg.purge_delta_temp;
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

  // ===== Зима/Лето =====
  // Авто-решение достоверно только при работающем вентиляторе И после
  // стабилизации показаний (season_stab_s): сразу после пуска поток ещё прогрет
  // остаточным теплом помещения/корпуса, а после стоянки датчик врёт в другую сторону
  static bool fanWasOn = false;
  static unsigned long fanOnSince = 0;
  bool fanOn = fanGet() > 0;
  if (fanOn && !fanWasOn) fanOnSince = millis();
  fanWasOn = fanOn;
  uint16_t stabS;
  settingsLock();
  stabS = cfg.season_stab_s;
  settingsUnlock();
  if (seasonMode == 1) curWinter = true;
  else if (seasonMode == 2) curWinter = false;
  // не оценивать при нагреве/продувке: поток прогрет остаточным теплом
  else if (supplyOk && fanOn && !purgePending && heaterGet() == 0 &&
           (millis() - fanOnSince) >= (unsigned long)stabS * 1000UL) {
    float t = sensorTemp(supplyIdx);
    bool wantW = curWinter;
    if (!curWinter && t <= wOn) wantW = true;
    else if (curWinter && t >= wOff) wantW = false;
    if (wantW != curWinter) {
      curWinter = wantW;
      settingsLock();
      cfg.season_winter = curWinter;
      settingsUnlock();
      settingsSave();
      LOGI("Сезон (авто): %s (приток %.1f°C)", curWinter ? "зима" : "лето", t);
      gotifyNotify(NOTIFY_MODE, 4, "Сезон",
                   "Автопереключение: %s (приток %.1f°C)", curWinter ? "зима" : "лето", t);
    }
  }
  summerBlocked = !curWinter;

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
  // детекция только в окне 10 мин после реальной работы нагрева — иначе тёплое
  // помещение после остановки ошибочно считалось бы залипанием
  if (stuckOn && outletOk && heaterGet() == 0 && !stuckLatch && (long)(millis() - heatWarmUntil) < 0) {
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
  } else if (heaterGet() > 0 || !outletOk || (long)(millis() - heatWarmUntil) >= 0) {
    stuckN = 0;
    stuckIdx = 0;
  }
  if (stuckLatch && outletOk && sensorTemp(outletIdx) < stuckLatchTemp - 3.0f) {
    stuckLatch = false;
    LOGI("Залипание снято: выход остыл");
    gotifyNotify(NOTIFY_ALARMS, 5, "Залипание снято", "Температура выхода снизилась");
  }

  // Перегрев стабилизатора (датчик VREG) — предупреждение
  bool vregOn;
  float vregLimit;
  settingsLock();
  vregOn = cfg.vreg_alarm_enabled;
  vregLimit = cfg.vreg_alarm_temp;
  settingsUnlock();
  int vi = sensorIndexByRole(SENSOR_VREG);
  if (vregOn && vi >= 0 && sensorPresent(vi)) {
    float tv = sensorTemp(vi);
    if (!vregHotLatch && tv >= vregLimit) {
      vregHotLatch = true;
      LOGE("ПЕРЕГРЕВ СТАБИЛИЗАТОРА: %.1f >= %.1f", tv, vregLimit);
      gotifyNotify(NOTIFY_ALARMS, 6, "Перегрев стабилизатора",
                   "%.1f°C >= порога %.1f°C, проверьте обдув блока", tv, vregLimit);
    } else if (vregHotLatch && tv < vregLimit - 5.0f) {
      vregHotLatch = false;
      LOGI("Стабилизатор остыл: %.1f", tv);
      gotifyNotify(NOTIFY_ALARMS, 4, "Стабилизатор остыл", "%.1f°C", tv);
    }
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

  // Динамический режим нагревателя: полоса температуры выхода.
  // Достигли максимума — выключить и ждать остывания до минимума (анти-перегрев).
  if (outCtl && outletOk && mode != MODE_OFF) {
    float to = sensorTemp(outletIdx);
    if (!outletHold && to >= outMax) {
      outletHold = true;
      LOGI("Динамический режим: выход %.1f >= %.1f, нагрев в паузе до остывания", to, outMax);
    } else if (outletHold && to <= outMin) {
      outletHold = false;
      LOGI("Динамический режим: выход %.1f <= %.1f, нагрев снова разрешён", to, outMin);
    }
    if (outletHold) heatTarget = 0;
  } else if (!outCtl) {
    outletHold = false;
  }

  // Супервизор безопасности (кроме сервисного обхода);
  // залипание и заморозка действуют всегда — это отказы оборудования
  blockReason = nullptr;
  if (stuckLatch)                      blockReason = "Залипло реле нагрева";
  else if (freezeLatch)                blockReason = "Замораживание выхода";
  else if (!bypass) {
    if (summerBlocked)               blockReason = "Летний режим — нагрев выключен";
    else if (overheatLatch)          blockReason = "Перегрев выхода";
    else if (!supplyOk)              blockReason = "Нет датчика притока";
    else if (!outletOk)              blockReason = "Нет датчика выхода";
    else if (fanGet() <= 0)          blockReason = "Нет обдува";
    else if (limitsMode == LIMITS_AUTO && damperGetState() != DAMPER_OPEN)
                                     blockReason = "Клапан не открыт";
  }
  if (blockReason && heatTarget > 0) heatTarget = 0;

  // Ограничение ступеней реально назначенными реле
  uint8_t heatMax = automationHeatMax();
  if (heatTarget > heatMax) heatTarget = heatMax;

  // ===== Последовательность пуска/остановки =====
  // Правила: вентилятор не работает при закрытом клапане (одновременные команды
  // допустимы); после работы нагрева при остановке — обязательная продувка
  // (вентилятор и открытый клапан), и только затем стоп и закрытие клапана.
  if (heaterGet() > 0 || heatTarget > 0) heatWarmUntil = millis() + 600000UL;
  if (heaterGet() > 0) heatWasOn = true;

  bool wantStop = (fanTarget == 0);
  if (purgePending) {
    heatTarget = 0;
    if (fanTarget < purgeSp) fanTarget = purgeSp;
    damperTarget = true;
    unsigned long elapsed = millis() - purgeStart;
    bool finished = false;
    if (smartPurge && purgeHot && outletOk && elapsed > 60000UL) {
      // инертность: первые 60 с не оцениваем; цель — остудить выход на дельту
      float to = sensorTemp(outletIdx);
      if (to <= purgeBaseline - purgeDelta) finished = true;
      else if (elapsed > (runonS ? (unsigned long)runonS * 1000UL : 600000UL) + 60000UL &&
               to > purgeBaseline - purgeDelta / 2.0f && !stuckLatch) {
        // нагрев был горячим, а за отведённое время почти не остыл — реле залипло
        stuckLatch = true;
        stuckLatchTemp = to;
        LOGE("ЗАЛИПЛО РЕЛЕ НАГРЕВА: за продувку выход остыл лишь на %.1f°C (база %.1f)",
             purgeBaseline - to, purgeBaseline);
        gotifyNotify(NOTIFY_ALARMS, 7, "Залипло реле нагрева",
                     "Выход %.1f°C не остывает после продувки (база %.1f°C) — обдув 100%%",
                     to, purgeBaseline);
      }
    } else if (elapsed >= (runonUntil - purgeStart)) {
      finished = true;   // таймер (обычная режима) истёк
    }
    if (finished) {
      purgePending = false;
      if (mode == MODE_MANUAL) {
        // ручной режим: возвращаем систему к запросу пользователя —
        // если вентилятор был включён, он продолжает работать
        fanTarget = fanReq;
        damperTarget = damperReq;
        LOGI("Продувка завершена (ручной режим — по запросу: fan=%d%%)", fanReq);
      } else {
        fanTarget = 0;
        damperTarget = false;
        LOGI("Продувка завершена, клапан закрывается");
      }
      char tbuf[64];
      tempsShort(tbuf, sizeof(tbuf));
      gotifyNotify(NOTIFY_PURGE, 3, "Продувка завершена", "Выход %.1f°C%s",
                   outletOk ? sensorTemp(outletIdx) : 0.0f, tbuf);
    }
  } else if (heatWasOn && (wantStop || (mode == MODE_MANUAL && heatTarget == 0))) {
    // продувка при остановке ИЛИ при выключении нагрева в ручном режиме
    // (вентилятор при этом сохраняется, см. завершение продувки)
    heatWasOn = false;
    purgePending = true;
    purgeStart = millis();
    runonUntil = millis() + (runonS ? (unsigned long)runonS * 1000UL : 60000UL);
    purgeBaseline = outletOk ? sensorTemp(outletIdx) : 0.0f;
    // «горячий» нагрев: выход заметно выше притока. Если нагреватель физически
    // обесточен — дельты нет, умная оценка залипания не включается
    purgeHot = outletOk && supplyOk &&
               (sensorTemp(outletIdx) > sensorTemp(supplyIdx) + 4.0f);
    heatTarget = 0;
    // если вентилятор уже крутит сильнее скорости продувки — не занижаем
    fanTarget = (fanTarget > (int)purgeSp) ? fanTarget : (int)purgeSp;
    damperTarget = true;
    char tbuf[64];
    tempsShort(tbuf, sizeof(tbuf));
    LOGI("Продувка: старт, выход %.1f°C, база %s", purgeBaseline, purgeHot ? "горячая" : "холодная");
    gotifyNotify(NOTIFY_PURGE, 3, "Продувка начата", "Выход %.1f°C, цель -%.1f°C, скорость %u%%%s",
                 purgeBaseline, smartPurge ? purgeDelta : 0.0f, purgeSp, tbuf);
  } else if (heatWasOn && heaterGet() == 0 && !wantStop) {
    heatWasOn = false;   // нагрев выключили, но система продолжает обдув
  }

  if (!bypass && !purgePending) {
    if (!damperTarget) fanTarget = 0;            // закрытый клапан — вентилятор не крутим
    else if (fanTarget > 0) damperTarget = true; // запуск — одновременное открытие
  }
  if (stuckLatch) { fanTarget = 100; damperTarget = true; }   // залипание — сквозная продувка

  // Применение (вентилятор первым — обдув до нагрева)
  if (fanTarget != fanGet()) fanSet(fanTarget);
  int damperIdx = relayIndexByRole(RELAY_DAMPER);
  if (damperIdx >= 0 && damperTarget != relayGet(damperIdx)) damperRequest(damperTarget);
  heaterSet(heatTarget);

  // сохранение последнего состояния (дебаунс 5 с, отдельный NVS-ключ)
  if (lastDirty && millis() - lastChange > 5000) {
    automationFlushLast();
  }
}