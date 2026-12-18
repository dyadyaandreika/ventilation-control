#include "heater.h"
#include "settings.h"
#include "logger.h"
#include "relays.h"
#include "gotify.h"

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
  LOGI("Нагрев: ступени=%u", stages);
  gotifyNotify(NOTIFY_HEAT, 3, "Нагрев", "Ступени нагрева: %u", stages);
}

uint8_t heaterGet() { return stages; }