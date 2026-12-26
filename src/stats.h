#pragma once
#include <Arduino.h>

// Счётчик перезагрузок, причина сброса, моточасы вентилятора/нагрева (NVS-ключ "stats")
void statsInit();
void statsTick();            // накопление моточасов + запись раз в 10 мин + напоминание о фильтре
void statsResetHours();      // сброс наработки и напоминания о фильтре
uint32_t statsReboots();
void statsResetReboots();    // сбросить счётчик перезагрузок
const char* statsResetReason();
float statsFanHours();
float statsHeatHours();
bool statsFilterDue();
