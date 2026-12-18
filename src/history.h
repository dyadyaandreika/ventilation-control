#pragma once
#include <Arduino.h>

// История температур/состояний: RAM-буфер 1440 точек (24 ч, шаг 1 мин)
void historyInit();
void historyTick();
uint16_t historyCount();
// точка: ts (epoch, 0 если время не синхронизировано), supply/outlet (NaN если нет датчика), fan, heat
struct HistPoint {
  uint32_t ts;
  float supply;
  float outlet;
  uint8_t fan;
  uint8_t heat;
};
uint16_t historyCopy(HistPoint* out, uint16_t max);   // старые первыми
