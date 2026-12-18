#pragma once
#include <Arduino.h>

// STA с таймаутом; при неудаче — точка доступа для настройки через веб
void wifiInit();
void wifiTick();
bool wifiIsAP();
bool wifiConnected();
String wifiStatusText();