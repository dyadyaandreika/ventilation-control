#pragma once
#include <Arduino.h>

#define MAX_SENSORS 2

void sensorsInit();
void sensorsTick();
float sensorTemp(int i);
bool sensorPresent(int i);
int sensorCount();