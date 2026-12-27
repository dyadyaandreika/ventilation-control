#include "update_check.h"
#include "settings.h"
#include "logger.h"
#include "gotify.h"
#include "wifi_manager.h"
#include "ota_manager.h"
#include <HTTPClient.h>
#include <Update.h>
#include <ArduinoJson.h>
#include <WiFi.h>

#ifndef FW_BUILD_NUM
#define FW_BUILD_NUM 0
#endif

static char serverVersion[32] = "";
static char serverNotes[96] = "";
static char serverUrl[128] = "";
static uint32_t serverBuild = 0;
static bool avail = false;
static unsigned long lastCheck = 0;
static bool everChecked = false;
static unsigned long lastNotifiedBuild = 0;

bool updateAvailable() { return avail; }
const char* updateServerVersion() { return serverVersion; }
const char* updateServerNotes() { return serverNotes; }
uint32_t updateServerBuild() { return serverBuild; }
unsigned long updateLastCheckAge() { return everChecked ? (millis() - lastCheck) : 0xFFFFFFFFUL; }

bool updateCheckNow() {
  char url[128];
  settingsLock();
  strlcpy(url, cfg.update_url, sizeof(url));
  settingsUnlock();
  if (!url[0] || WiFi.status() != WL_CONNECTED) return false;

  HTTPClient http;
  http.setConnectTimeout(3000);
  http.setTimeout(5000);
  if (!http.begin(url)) return false;
  int code = http.GET();
  if (code != 200) {
    LOGW("Обновление: сервер ответил %d", code);
    http.end();
    return false;
  }
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, http.getStream());
  http.end();
  if (err) {
    LOGW("Обновление: не JSON (%s)", err.c_str());
    return false;
  }

  serverBuild = doc["build"] | 0;
  strlcpy(serverVersion, doc["version"] | "", sizeof(serverVersion));
  strlcpy(serverNotes, doc["notes"] | "", sizeof(serverNotes));
  strlcpy(serverUrl, doc["url"] | "", sizeof(serverUrl));
  lastCheck = millis();
  everChecked = true;

  bool fresh = serverBuild > (uint32_t)FW_BUILD_NUM;
  avail = fresh;
  if (fresh) {
    LOGI("Обновление: доступна %s (build %lu, текущий %d)",
         serverVersion, (unsigned long)serverBuild, (int)FW_BUILD_NUM);
    if (lastNotifiedBuild != serverBuild) {
      lastNotifiedBuild = serverBuild;
      gotifyNotify(NOTIFY_UPDATE, 5, "Доступна прошивка", "%s — установите в веб-интерфейсе", serverVersion);
    }
  } else {
    LOGD("Обновление: сервер %.8s, новее нет (build %lu vs %d)",
         serverVersion, (unsigned long)serverBuild, (int)FW_BUILD_NUM);
  }
  return fresh;
}

void updateInit() {
  // первая проверка — по пути updateTick, не раньше 60 с после загрузки
}

void updateTick() {
  bool enabled;
  uint16_t intervalMin;
  char url[128];
  settingsLock();
  enabled = cfg.update_check_enabled;
  intervalMin = cfg.update_interval_min;
  strlcpy(url, cfg.update_url, sizeof(url));
  settingsUnlock();
  if (!enabled || !url[0]) return;
  unsigned long age = everChecked ? (millis() - lastCheck) : 0xFFFFFFFFUL;
  if (age < (unsigned long)intervalMin * 60000UL) return;
  // старт не раньше 60 с после загрузки
  if (millis() < 60000) return;
  updateCheckNow();
}

bool updateFlashFromServer() {
  if (!serverUrl[0]) return false;
  if (otaBusy()) return false;   // не совмещать с веб-OTA
  HTTPClient http;
  http.setConnectTimeout(3000);
  http.setTimeout(10000);
  if (!http.begin(serverUrl)) return false;
  int code = http.GET();
  if (code != 200) { http.end(); return false; }
  int size = http.getSize();
  if (!Update.begin(size > 0 ? size : UPDATE_SIZE_UNKNOWN)) {
    LOGE("Обновление: Update.begin — %s", Update.errorString());
    http.end();
    return false;
  }
  WiFiClient* stream = http.getStreamPtr();
  uint32_t received = 0;
  uint32_t lastProgressLog = 0;
  while (http.connected() || (size > 0 && (int)received < size)) {
    size_t availBytes = stream->available();
    if (availBytes) {
      uint8_t buf[1024];
      size_t n = availBytes > sizeof(buf) ? sizeof(buf) : availBytes;
      int r = stream->readBytes(buf, n);
      if (r <= 0) break;
      if (Update.write(buf, r) != (size_t)r) {
        LOGE("Обновление: ошибка записи");
        Update.end();
        http.end();
        return false;
      }
      received += r;
      if (received - lastProgressLog > 100 * 1024) {
        lastProgressLog = received;
        LOGD("Обновление: загружено %lu КБ", (unsigned long)(received / 1024));
      }
    } else {
      delay(2);
    }
  }
  http.end();
  if (size > 0 && received != (uint32_t)size) {
    LOGE("Обновление: недокачано %lu/%d", (unsigned long)received, size);
    Update.end();
    return false;
  }
  if (!Update.end(true)) {
    LOGE("Обновление: Update.end — %s", Update.errorString());
    return false;
  }
  LOGI("Обновление: прошита %s, перезагрузка", serverVersion);
  delay(500);
  ESP.restart();
  return true;
}
