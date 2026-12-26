#include "stats.h"
#include "settings.h"
#include "logger.h"
#include "fan.h"
#include "heater.h"
#include "gotify.h"
#include <Preferences.h>
#include <esp_system.h>
#include <string.h>

struct Stats {
  uint32_t reboots;
  uint32_t fanSec;
  uint32_t heatSec;
  bool filterNotified;
};

static Stats st;
static char reason[32];
static unsigned long lastAccum = 0;
static unsigned long lastSave = 0;

static void statsSave() {
  Preferences p;
  p.begin("vent", false);
  p.putBytes("stats", &st, sizeof(st));
  p.end();
}

void statsInit() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:   strlcpy(reason, "Включение питания", sizeof(reason)); break;
    case ESP_RST_EXT:       strlcpy(reason, "Внешний сброс", sizeof(reason)); break;
    case ESP_RST_SW:        strlcpy(reason, "Программный сброс", sizeof(reason)); break;
    case ESP_RST_PANIC:     strlcpy(reason, "Паника/исключение", sizeof(reason)); break;
    case ESP_RST_INT_WDT:   strlcpy(reason, "Watchdog прерываний", sizeof(reason)); break;
    case ESP_RST_TASK_WDT:  strlcpy(reason, "Watchdog задач", sizeof(reason)); break;
    case ESP_RST_WDT:       strlcpy(reason, "Прочий watchdog", sizeof(reason)); break;
    case ESP_RST_DEEPSLEEP: strlcpy(reason, "Выход из deep sleep", sizeof(reason)); break;
    case ESP_RST_BROWNOUT:  strlcpy(reason, "Brownout (просадка питания)", sizeof(reason)); break;
    default:                strlcpy(reason, "Прочее", sizeof(reason)); break;
  }

  memset(&st, 0, sizeof(st));
  Preferences p;
  p.begin("vent", false);
  // старый blob (4 байта) заполняет только reboots, остальные поля остаются 0
  p.getBytes("stats", &st, sizeof(st));
  st.reboots++;
  p.putBytes("stats", &st, sizeof(st));
  p.end();
  lastAccum = millis();
  lastSave = millis();
}

void statsTick() {
  unsigned long now = millis();
  uint32_t dt = (now - lastAccum) / 1000;
  if (dt >= 1) {
    lastAccum += (unsigned long)dt * 1000UL;
    if (fanGet() > 0) st.fanSec += dt;
    if (heaterGet() > 0) st.heatSec += dt;
  }

  uint16_t limit;
  settingsLock();
  limit = cfg.filter_hours_limit;
  settingsUnlock();
  if (limit > 0 && !st.filterNotified && st.fanSec >= (uint32_t)limit * 3600UL) {
    st.filterNotified = true;
    LOGW("Фильтр: наработка %lu ч — пора заменить", (unsigned long)(st.fanSec / 3600));
    gotifyNotify(NOTIFY_ALARMS, 5, "Замена фильтра",
                 "Наработка вентилятора %lu ч (порог %u ч)", (unsigned long)(st.fanSec / 3600), limit);
    statsSave();
  }

  if (now - lastSave > 600000) {
    lastSave = now;
    statsSave();
  }
}

void statsResetHours() {
  st.fanSec = 0;
  st.heatSec = 0;
  st.filterNotified = false;
  statsSave();
  LOGI("Наработка вентилятора/нагрева сброшена");
}

uint32_t statsReboots() { return st.reboots; }
void statsResetReboots() { st.reboots = 0; statsSave(); LOGI("Счётчик перезагрузок сброшен"); }
const char* statsResetReason() { return reason; }
float statsFanHours() { return st.fanSec / 3600.0f; }
float statsHeatHours() { return st.heatSec / 3600.0f; }
bool statsFilterDue() { return st.filterNotified; }
