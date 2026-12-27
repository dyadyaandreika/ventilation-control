#pragma once
#include <Arduino.h>

// Проверка обновлений на сервере пользователя.
// Формат ответа: JSON {"build": <int>, "version": "<строка>",
//                     "url": "<http.../firmware.bin>", "notes": "<опц>"}
void updateInit();
void updateTick();                   // периодическая проверка (Core0)
bool updateCheckNow();               // ручная проверка; true = найдена новая версия
bool updateAvailable();
const char* updateServerVersion();
const char* updateServerNotes();
uint32_t updateServerBuild();
unsigned long updateLastCheckAge();  // мс с последней проверки; ULONG_MAX = ещё не было
// Скачать url и прошить через Update (блокирует Core0 на время загрузки).
// true = успех (устройство сейчас перезагрузится).
bool updateFlashFromServer();
