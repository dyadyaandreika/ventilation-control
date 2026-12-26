#include "heater.h"
#include "settings.h"
#include "logger.h"
#include "relays.h"
#include "gotify.h"
#include "sensors.h"

static uint8_t stages = 0;

void heaterInit() {
  stages = 0;
}

void heaterSet(uint8_t s) {
  if (s > 2) s = 2;
  if (s == stages) return;
  stages = s;
  int i1 = relayIndexByRole(RELAY_HEAT1);
  int i2 = relayIndexByRole(RELAY_HEAT2);
  if (i1 >= 0) relaySet(i1, stages >= 1);
  if (i2 >= 0) relaySet(i2, stages >= 2);
  int si = sensorIndexByRole(SENSOR_SUPPLY);
  int oi = sensorIndexByRole(SENSOR_OUTLET);
  char ts[10], to[10];
  if (si >= 0 && sensorPresent(si)) snprintf(ts, sizeof(ts), "%.1f", sensorTemp(si));
  else snprintf(ts, sizeof(ts), "н/д");
  if (oi >= 0 && sensorPresent(oi)) snprintf(to, sizeof(to), "%.1f", sensorTemp(oi));
  else snprintf(to, sizeof(to), "н/д");
  LOGI("Нагрев: ступени=%u", stages);
  gotifyNotify(NOTIFY_HEAT, 3, "Нагрев", "Ступени: %u, приток %s / выход %s °C", stages, ts, to);
}

uint8_t heaterGet() { return stages; }