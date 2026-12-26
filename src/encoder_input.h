#pragma once
#include <Arduino.h>

void encoderInit();
int encoderRead();            // щелчки с прошлого вызова; копит позицию для веб
void encoderButtonTick();
bool encClickTake();          // забрать событие короткого нажатия
bool encLongTake();           // забрать событие длинного нажатия
bool encPressed();
int32_t encPosition();
int encLastDelta();

// диагностика: счётчик прерываний и сырые уровни каналов
uint32_t encIsrHits();
uint32_t encIsrNoise();
uint8_t encClkLevel();
uint8_t encDtLevel();