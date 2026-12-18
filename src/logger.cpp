#include "logger.h"
#include "settings.h"
#include <WiFi.h>
#include <WiFiUdp.h>
#include <stdarg.h>
#include <time.h>

static WiFiUDP udp;
static SemaphoreHandle_t logMutex = nullptr;
static bool udpBegun = false;

static LogEvent ring[60];
static volatile uint8_t ringHead = 0;
static volatile uint8_t ringCount = 0;
static portMUX_TYPE ringMux = portMUX_INITIALIZER_UNLOCKED;

uint8_t logRingCopy(LogEvent* out, uint8_t max) {
  portENTER_CRITICAL(&ringMux);
  uint8_t n = ringCount < max ? ringCount : max;
  for (uint8_t i = 0; i < n; i++) {
    uint8_t idx = (ringHead + 60 - 1 - i) % 60;
    out[i] = ring[idx];
  }
  portEXIT_CRITICAL(&ringMux);
  return n;
}

void loggerInit() {
  logMutex = xSemaphoreCreateMutex();
  // UDP-сокет открываем лениво: до инициализации Wi-Fi/lwIP udp.begin небезопасен
}

static uint8_t severityToSyslog(uint8_t sev) {
  switch (sev) {
    case LOG_ERR:  return 3;
    case LOG_WARN: return 4;
    case LOG_INFO: return 6;
    default:       return 7;
  }
}

// обрезка буфера могла разрезать многобайтовый UTF-8 символ — убираем хвост
static void utf8TrimTail(char* s) {
  size_t l = strlen(s);
  if (l == 0) return;
  size_t i = l;
  while (i > 0 && (s[i - 1] & 0xC0) == 0x80) i--;
  if (i == 0) { s[0] = '\0'; return; }
  unsigned char lead = (unsigned char)s[i - 1];
  if (lead < 0x80) return;
  int need = lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : 2;
  if ((int)(l - (i - 1)) < need) s[i - 1] = '\0';
}

void logMsg(uint8_t severity, const char* fmt, ...) {
  char msg[256];
  va_list args;
  va_start(args, fmt);
  vsnprintf(msg, sizeof(msg), fmt, args);
  va_end(args);

  if (severity <= LOG_INFO) {
    uint32_t ts = (uint32_t)time(nullptr);
    portENTER_CRITICAL(&ringMux);
    LogEvent& e = ring[ringHead];
    e.ts = ts;
    e.sev = severity;
    strlcpy(e.text, msg, sizeof(e.text));
    utf8TrimTail(e.text);
    ringHead = (ringHead + 1) % 60;
    if (ringCount < 60) ringCount++;
    portEXIT_CRITICAL(&ringMux);
  }

  bool serialDebug;
  bool syslogOn;
  uint8_t logLevel;
  char syslogIp[16];
  uint16_t syslogPort;
  char hostname[32];
  settingsLock();
  serialDebug = cfg.serial_debug;
  syslogOn = cfg.syslog_enabled;
  logLevel = cfg.log_level;
  strlcpy(syslogIp, cfg.syslog_ip, sizeof(syslogIp));
  syslogPort = cfg.syslog_port;
  strlcpy(hostname, cfg.hostname, sizeof(hostname));
  settingsUnlock();

  // Serial: ошибки/предупреждения всегда, остальное при serial_debug
  if (severity <= LOG_WARN || serialDebug) {
    const char* tag = severity == LOG_ERR ? "ERR" : severity == LOG_WARN ? "WARN" : severity == LOG_INFO ? "INFO" : "DBG";
    Serial.printf("[%lu][%s] %s\n", millis(), tag, msg);
  }

  // DEBUG в syslog — только при подробном уровне логирования
  if (severity == LOG_DEBUG && logLevel != LOG_VERBOSE) return;
  if (!syslogOn || WiFi.status() != WL_CONNECTED) return;

  char stamp[24];
  time_t now = time(nullptr);
  if (now > 1700000000) {
    struct tm tmv;
    localtime_r(&now, &tmv);
    strftime(stamp, sizeof(stamp), "%b %d %H:%M:%S", &tmv);
  } else {
    snprintf(stamp, sizeof(stamp), "Jan  1 00:00:00");
  }

  char packet[384];
  int pri = 16 * 8 + severityToSyslog(severity);   // facility local0
  snprintf(packet, sizeof(packet), "<%d>%s %s vent: %s", pri, stamp, hostname, msg);

  // только числовой IP: beginPacket(char*) делает DNS даже для "1.2.3.4"
  IPAddress ip;
  if (!ip.fromString(syslogIp)) return;

  // мьютекс, не критическая секция: сетевые вызовы могут блокировать
  if (!logMutex || xSemaphoreTake(logMutex, pdMS_TO_TICKS(100)) != pdTRUE) return;
  if (!udpBegun) {
    udp.begin(0);
    udpBegun = true;
  }
  udp.beginPacket(ip, syslogPort);
  udp.write((const uint8_t*)packet, strlen(packet));
  udp.endPacket();
  xSemaphoreGive(logMutex);
}