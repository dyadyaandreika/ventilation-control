#pragma once
#include <Arduino.h>

// Две ступени электронагрева (реле с ролями HEAT1/HEAT2)
void heaterInit();
void heaterSet(uint8_t stages);   // 0/1/2, с логированием
uint8_t heaterGet();