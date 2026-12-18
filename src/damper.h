#pragma once
#include <Arduino.h>

// Клапан: пружинный привод (реле включено = открыт), концевики — сухие контакты на GND
enum DamperState : uint8_t { DAMPER_CLOSED = 0, DAMPER_OPENING, DAMPER_OPEN, DAMPER_CLOSING, DAMPER_FAULT };

void damperInit();
void damperTick();
void damperRequest(bool open);
DamperState damperGetState();
const char* damperStateName();
bool damperLimitOpen();
bool damperLimitClosed();