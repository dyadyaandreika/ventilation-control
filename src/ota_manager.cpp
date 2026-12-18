#include "ota_manager.h"
#include "settings.h"
#include "logger.h"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#define DEF_OTA_PASS "changeme123"
#endif
#include <ArduinoOTA.h>
#include <Update.h>
#include <WiFi.h>

static volatile bool running = false;
static WebServer* webServer = nullptr;
static bool authFail = false;

bool otaBusy() { return running; }

// HTTP OTA защищён так же, как API управления: галочка + токен X-API-Key
static bool otaAllowed() {
  bool enabled;
  char token[33];
  settingsLock();
  enabled = cfg.web_enabled && cfg.api_control_enabled;
  strlcpy(token, cfg.api_token, sizeof(token));
  settingsUnlock();
  if (!enabled) return false;
  if (token[0] && webServer->header("X-API-Key") != token) return false;
  return true;
}

void otaInit() {
  char host[32];
  settingsLock();
  strlcpy(host, cfg.hostname, sizeof(host));
  settingsUnlock();

  ArduinoOTA.setHostname(host);
  ArduinoOTA.setPassword(DEF_OTA_PASS);

  ArduinoOTA.onStart([]() {
    running = true;
    LOGI("OTA: старт (%s)", ArduinoOTA.getCommand() == U_FLASH ? "прошивка" : "ФС");
  });
  ArduinoOTA.onEnd([]() {
    running = false;
    LOGI("OTA: завершено");
  });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    Serial.printf("OTA: %u%%\r", progress / (total / 100));
  });
  ArduinoOTA.onError([](ota_error_t error) {
    running = false;
    LOGE("OTA: ошибка %u", error);
  });

  ArduinoOTA.begin();
}

void otaTick() { ArduinoOTA.handle(); }

static void handleUploadComplete() {
  webServer->sendHeader("Connection", "close");
  if (authFail) {
    authFail = false;
    webServer->send(403, "application/json", "{\"success\":false,\"message\":\"OTA запрещена: API управления выключен или неверный токен\"}");
    return;
  }
  webServer->send(200, "application/json", "{\"success\":true,\"message\":\"Обновление успешно! Перезагрузка...\"}");
  delay(1000);
  ESP.restart();
}

static void handleUpload() {
  HTTPUpload& upload = webServer->upload();
  if (upload.status == UPLOAD_FILE_START) {
    authFail = !otaAllowed();
    if (authFail) {
      LOGW("OTA HTTP: отказ (API управления выключен или неверный токен)");
      return;
    }
    running = true;
    LOGI("OTA HTTP: начало загрузки %s", upload.filename.c_str());
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
      LOGE("OTA HTTP: Update.begin ошибка %d", Update.getError());
    }
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (authFail) return;
    if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
      LOGE("OTA HTTP: ошибка записи %d", Update.getError());
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    if (authFail) return;
    if (Update.end(true)) {
      LOGI("OTA HTTP: успешно, %u байт", upload.totalSize);
    } else {
      LOGE("OTA HTTP: ошибка завершения %d", Update.getError());
    }
    running = false;
  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    Update.end();
    running = false;
    LOGW("OTA HTTP: прервано");
  }
}

void otaRegisterRoutes(WebServer& srv) {
  webServer = &srv;
  srv.on("/ota/update", HTTP_POST, handleUploadComplete, handleUpload);
}