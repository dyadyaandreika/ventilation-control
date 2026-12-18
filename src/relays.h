#pragma once
#include <Arduino.h>

void relaysInit();
void relaySet(int idx, bool on);
void relayToggle(int idx);
bool relayGet(int idx);