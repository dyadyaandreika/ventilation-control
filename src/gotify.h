#pragma once
#include <Arduino.h>

// Gotify push-уведомления (HTTP POST /message?token=...)
enum NotifyType : uint8_t {
  NOTIFY_ALARMS = 0,   // аварии: перегрев, клапан, датчики
  NOTIFY_MODE,         // смена режима OFF/MANUAL/AUTO
  NOTIFY_HEAT,         // включение/выключение ступеней нагрева
  NOTIFY_DAMPER,       // состояния клапана
  NOTIFY_BOOT,         // загрузка устройства
  NOTIFY_NET,          // Wi-Fi / MQTT: потеря и восстановление
  NOTIFY_PURGE,        // продувка: старт/финиш, температуры
  NOTIFY_UPDATE        // доступна новая прошивка
};
#define NOTIFY_TYPES_COUNT 8

void gotifyInit();
void gotifyTick();
void gotifyNotify(uint8_t type, uint8_t priority, const char* title, const char* fmt, ...);

// Синхронная тестовая отправка с текущими (сохранёнными) настройками.
// Не зависит от gotify_enabled и галочек типов.
// Возвращает HTTP-код (200 = успех), отрицательный код ошибки соединения HTTPClient
// или: -100 нет сервера/токена, -101 нет Wi-Fi, -102 неверный URL.
int gotifySendTest();