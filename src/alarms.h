#pragma once
#include <Arduino.h>

// Единый сбор аварий/предупреждений для веб и LCD
enum AlarmCode : uint8_t {
  AL_DAMPER_FAULT = 0,   // блокирующие
  AL_OVERHEAT,
  AL_HEAT_BLOCK,
  AL_FREEZE,
  AL_HEAT_STUCK,
  AL_SENSORS_NONE,       // предупреждения (не блокируют работу системы)
  AL_SENSOR_LOST,
  AL_WIFI_AP,
  AL_WIFI_DOWN,
  AL_MQTT_DOWN,
  AL_NTP_NONE,
  AL_GOTIFY_CFG,
  AL_FILTER,
  AL_VREG_HOT,
  AL_UPDATE
};

struct AlarmItem {
  uint8_t code;
  bool blocking;
  uint8_t arg;        // номер датчика и т.п.
  char text[96];      // русский текст для веб (UTF-8: кириллица = 2 байта/символ)
};

// Собирает все активные аварии, блокирующие — первыми. Возвращает количество.
int alarmsCollect(AlarmItem* out, int maxItems);

// Короткий латинский текст для LCD (16 символов)
const char* alarmLcdText(const AlarmItem& a);