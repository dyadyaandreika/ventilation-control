#pragma once
#include <Arduino.h>

#define MAX_SENSORS 3

void sensorsInit();
void sensorsTick();
float sensorTemp(int i);
bool sensorPresent(int i);
int sensorCount();

// ROM обнаруженного датчика i (для списка «Найденные датчики» в настройках)
void sensorDetRom(int i, uint8_t out[8]);