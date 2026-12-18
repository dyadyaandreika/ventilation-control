#pragma once
#include <Arduino.h>

// ======================================================
//  ЛОГГЕР: Serial + syslog (UDP, RFC3164, facility local0)
// ======================================================

enum LogSeverity : uint8_t { LOG_ERR = 0, LOG_WARN, LOG_INFO, LOG_DEBUG };

void loggerInit();
void logMsg(uint8_t severity, const char* fmt, ...);

// кольцевой журнал событий в RAM (60 записей, без DEBUG) для веб-страницы
struct LogEvent {
  uint32_t ts;
  uint8_t sev;
  char text[96];
};
uint8_t logRingCopy(LogEvent* out, uint8_t max);   // новые первыми, возвращает count

#define LOGE(...) logMsg(LOG_ERR,  __VA_ARGS__)
#define LOGW(...) logMsg(LOG_WARN, __VA_ARGS__)
#define LOGI(...) logMsg(LOG_INFO, __VA_ARGS__)
#define LOGD(...) logMsg(LOG_DEBUG, __VA_ARGS__)