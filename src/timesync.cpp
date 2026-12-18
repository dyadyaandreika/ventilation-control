#include "timesync.h"
#include "settings.h"
#include "logger.h"
#include <esp_sntp.h>
#include <time.h>

void timeSyncApply() {
  // esp_sntp хранит указатель на имя сервера — буфер обязан жить постоянно
  static char server[64];
  char tz[32];
  uint16_t intervalMin;
  settingsLock();
  strlcpy(server, cfg.ntp_server, sizeof(server));
  strlcpy(tz, cfg.timezone, sizeof(tz));
  intervalMin = cfg.ntp_interval_min;
  settingsUnlock();

  if (server[0] == '\0') strlcpy(server, "pool.ntp.org", sizeof(server));
  if (intervalMin < 1) intervalMin = 1;

  configTzTime(tz, server);
  esp_sntp_set_sync_interval((uint32_t)intervalMin * 60000UL);
}

void timeSyncInit() {
  timeSyncApply();
  LOGI("NTP: сервер=%s, интервал=%u мин", cfg.ntp_server, cfg.ntp_interval_min);
}

bool timeSynced() {
  // валидный epoch = время получено по NTP (другого источника времени на плате нет);
  // sntp_get_sync_status() ненадёжен после повторного configTzTime
  return time(nullptr) > 1700000000;
}

String timeString() {
  time_t now = time(nullptr);
  if (now < 1700000000) return "--.-- --:--:--";
  struct tm tmv;
  localtime_r(&now, &tmv);
  char buf[24];
  strftime(buf, sizeof(buf), "%d.%m %H:%M:%S", &tmv);
  return String(buf);
}