#include "relays.h"
#include "pins.h"
#include "settings.h"
#include "logger.h"

static const int relayPins[RELAY_COUNT] = {RELAY_PIN_1, RELAY_PIN_2, RELAY_PIN_3, RELAY_PIN_4};
static bool states[RELAY_COUNT] = {false, false, false, false};

void relaysInit() {
  for (int i = 0; i < RELAY_COUNT; i++) {
    pinMode(relayPins[i], OUTPUT);
    digitalWrite(relayPins[i], HIGH);   // активный LOW: HIGH = выключено
    states[i] = false;
  }
}

void relaySet(int idx, bool on) {
  if (idx < 0 || idx >= RELAY_COUNT) return;
  if (states[idx] == on) return;
  states[idx] = on;
  digitalWrite(relayPins[idx], on ? LOW : HIGH);
  uint8_t role;
  settingsLock();
  role = cfg.relay_role[idx];
  settingsUnlock();
  LOGI("Реле %d (%s): %s", idx + 1, relayRoleName(role), on ? "ВКЛ" : "ВЫКЛ");
}

void relayToggle(int idx) {
  if (idx < 0 || idx >= RELAY_COUNT) return;
  relaySet(idx, !states[idx]);
}

bool relayGet(int idx) {
  return (idx >= 0 && idx < RELAY_COUNT) ? states[idx] : false;
}