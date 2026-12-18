#include "history.h"
#include "settings.h"
#include "sensors.h"
#include "fan.h"
#include "heater.h"
#include <math.h>
#include <string.h>
#include <time.h>

#define HIST_MAX 1440
#define HIST_INTERVAL_MS 60000

static HistPoint buf[HIST_MAX];
static uint16_t head = 0;
static uint16_t count = 0;
static unsigned long lastSample = 0;
// мьютекс, не спинлок: копирование 23 КБ не должно запрещать прерывания энкодера
static SemaphoreHandle_t histMutex = nullptr;

void historyInit() {
  histMutex = xSemaphoreCreateMutex();
  memset(buf, 0, sizeof(buf));
  head = 0;
  count = 0;
  lastSample = millis() - HIST_INTERVAL_MS;   // первая точка сразу после старта
}

void historyTick() {
  if (millis() - lastSample < HIST_INTERVAL_MS) return;
  lastSample = millis();

  HistPoint p;
  p.ts = (uint32_t)time(nullptr);
  if (p.ts < 1700000000UL) p.ts = 0;
  int si = sensorIndexByRole(SENSOR_SUPPLY);
  int oi = sensorIndexByRole(SENSOR_OUTLET);
  p.supply = (si >= 0 && sensorPresent(si)) ? sensorTemp(si) : NAN;
  p.outlet = (oi >= 0 && sensorPresent(oi)) ? sensorTemp(oi) : NAN;
  p.fan = (uint8_t)fanGet();
  p.heat = heaterGet();

  if (histMutex && xSemaphoreTake(histMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
    buf[head] = p;
    head = (head + 1) % HIST_MAX;
    if (count < HIST_MAX) count++;
    xSemaphoreGive(histMutex);
  }
}

uint16_t historyCount() { return count; }

uint16_t historyCopy(HistPoint* out, uint16_t max) {
  if (!histMutex || xSemaphoreTake(histMutex, pdMS_TO_TICKS(100)) != pdTRUE) return 0;
  uint16_t n = count < max ? count : max;
  uint16_t start = (head + HIST_MAX - n) % HIST_MAX;
  for (uint16_t i = 0; i < n; i++) {
    out[i] = buf[(start + i) % HIST_MAX];
  }
  xSemaphoreGive(histMutex);
  return n;
}
