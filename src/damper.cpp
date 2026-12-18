#include "damper.h"
#include "pins.h"
#include "settings.h"
#include "logger.h"
#include "relays.h"
#include "gotify.h"
#include <EventButton.h>

static EventButton limitOpen(LIMIT_OPEN_PIN);
static EventButton limitClosed(LIMIT_CLOSED_PIN);

static DamperState state = DAMPER_CLOSED;
static bool lastRelayOn = false;
static unsigned long moveStart = 0;
static bool faultLogged = false;

void damperInit() {
  limitOpen.begin();
  limitClosed.begin();
  int idx = relayIndexByRole(RELAY_DAMPER);
  lastRelayOn = (idx >= 0) ? relayGet(idx) : false;
  moveStart = millis();
}

void damperRequest(bool open) {
  int idx = relayIndexByRole(RELAY_DAMPER);
  if (idx < 0) {
    LOGW("Клапан: реле с ролью 'Клапан' не назначено");
    return;
  }
  relaySet(idx, open);
}

void damperTick() {
  limitOpen.update();
  limitClosed.update();

  int idx = relayIndexByRole(RELAY_DAMPER);
  if (idx < 0) {
    state = DAMPER_CLOSED;
    return;
  }
  bool on = relayGet(idx);
  if (on != lastRelayOn) {
    lastRelayOn = on;
    moveStart = millis();
    faultLogged = false;
  }

  uint8_t limitsMode;
  uint16_t timeoutS;
  settingsLock();
  limitsMode = cfg.limits_mode;
  timeoutS = cfg.damper_timeout_s;
  settingsUnlock();
  unsigned long timeoutMs = (unsigned long)timeoutS * 1000UL;

  DamperState prev = state;

  if (limitsMode == LIMITS_OFF) {
    // концевиков нет: состояние по времени хода
    bool traveled = millis() - moveStart >= timeoutMs;
    state = on ? (traveled ? DAMPER_OPEN : DAMPER_OPENING)
               : (traveled ? DAMPER_CLOSED : DAMPER_CLOSING);
  } else {
    bool lo = limitOpen.isPressed();
    bool lc = limitClosed.isPressed();
    if (lo && lc) {
      state = DAMPER_FAULT;
      if (!faultLogged) {
        LOGE("Клапан: оба концевика замкнуты — неисправность");
        gotifyNotify(NOTIFY_ALARMS, 7, "Авария клапана", "Оба концевика замкнуты одновременно");
        faultLogged = true;
      }
    } else if (lo) {
      state = DAMPER_OPEN;
    } else if (lc) {
      state = DAMPER_CLOSED;
    } else {
      state = on ? DAMPER_OPENING : DAMPER_CLOSING;
      if (millis() - moveStart > timeoutMs) {
        state = DAMPER_FAULT;
        if (!faultLogged) {
          LOGE("Клапан: таймаут хода (%u с), концевик не сработал", timeoutS);
          gotifyNotify(NOTIFY_ALARMS, 7, "Авария клапана", "Таймаут хода %u с — концевик не сработал", timeoutS);
          faultLogged = true;
        }
      }
    }
  }

  if (state != prev && state != DAMPER_FAULT) {
    LOGI("Клапан: %s", damperStateName());
    gotifyNotify(NOTIFY_DAMPER, 2, "Клапан", "Клапан: %s", damperStateName());
  }
}

DamperState damperGetState() { return state; }

const char* damperStateName() {
  switch (state) {
    case DAMPER_CLOSED:  return "Закрыт";
    case DAMPER_OPENING: return "Открывается";
    case DAMPER_OPEN:    return "Открыт";
    case DAMPER_CLOSING: return "Закрывается";
    default:             return "АВАРИЯ";
  }
}

bool damperLimitOpen()   { return limitOpen.isPressed(); }
bool damperLimitClosed() { return limitClosed.isPressed(); }