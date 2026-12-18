#pragma once
#include <Arduino.h>

void timeSyncInit();
void timeSyncApply();
bool timeSynced();
String timeString();