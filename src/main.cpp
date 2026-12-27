#include <Arduino.h>
#include "pins.h"
#include "settings.h"
#include "logger.h"
#include "timesync.h"
#include "wifi_manager.h"
#include "sensors.h"
#include "relays.h"
#include "fan.h"
#include "encoder_input.h"
#include "ui_lcd.h"
#include "ota_manager.h"
#include "web_server.h"
#include "automation.h"
#include "damper.h"
#include "heater.h"
#include "mqtt_ha.h"
#include "gotify.h"
#include "stats.h"
#include "history.h"
#include "update_check.h"

#ifndef FW_VERSION
#define FW_VERSION "dev"
#endif

static TaskHandle_t taskCore0Handle = NULL;
static TaskHandle_t taskCore1Handle = NULL;

// ======================================================
//  CORE 0: Wi-Fi, Web, OTA, NTP, syslog
// ======================================================
static void taskCore0(void* pvParameters) {
  LOGI("Core 0: Wi-Fi, Web, OTA запущен");
  unsigned long lastVerbose = 0;
  while (true) {
    wifiTick();
    otaTick();
    webTick();
    mqttTick();
    gotifyTick();
    updateTick();

    bool verbose;
    uint8_t mode;
    settingsLock();
    verbose = (cfg.log_level == LOG_VERBOSE);
    mode = cfg.mode;
    settingsUnlock();
    if (verbose && millis() - lastVerbose > 10000) {
      lastVerbose = millis();
      LOGD("Статус: T1=%.1f T2=%.1f fan=%d%% режим=%s клапан=%s нагрев=%u",
           sensorTemp(0), sensorTemp(1), fanGet(), modeName(mode), damperStateName(), heaterGet());
    }
    vTaskDelay(5 / portTICK_PERIOD_MS);
  }
}

// ======================================================
//  CORE 1: датчики, энкодер, LCD, управление
// ======================================================
static void taskCore1(void* pvParameters) {
  LOGI("Core 1: датчики, энкодер, LCD запущен");
  while (true) {
    sensorsTick();
    automationTick();
    statsTick();
    historyTick();
    encoderButtonTick();
    uiLcdTick();
    vTaskDelay(5 / portTICK_PERIOD_MS);
  }
}

// ======================================================
//  SETUP
// ======================================================
void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n========================================");
  Serial.println("  УПРАВЛЕНИЕ ВЕНТИЛЯЦИЕЙ (MODULAR)");
  Serial.printf("  FW: %s\n", FW_VERSION);
  Serial.println("========================================");

  settingsInit();
  loggerInit();
  statsInit();
  LOGI("Старт прошивки %s (сброс: %s, всего перезагрузок: %lu)",
       FW_VERSION, statsResetReason(), (unsigned long)statsReboots());

  relaysInit();      // безопасное состояние: всё выключено
  fanInit();
  sensorsInit();     // отсутствие датчиков не фатально
  historyInit();
  encoderInit();
  uiLcdInit();       // отсутствие LCD не фатально
  wifiInit();        // STA 15 с, при неудаче — AP для настройки
  timeSyncInit();
  otaInit();
  webInit();
  automationInit();
  mqttInit();
  gotifyInit();
  updateInit();
  gotifyNotify(NOTIFY_BOOT, 5, "Вентиляция запущена", "FW %s, %s", FW_VERSION, wifiStatusText().c_str());

  xTaskCreatePinnedToCore(taskCore0, "Core0_Task", 16000, NULL, 1, &taskCore0Handle, 0);
  xTaskCreatePinnedToCore(taskCore1, "Core1_Task", 15000, NULL, 2, &taskCore1Handle, 1);
  LOGI("Задачи созданы на Core 0 и Core 1");
}

void loop() {
  vTaskDelay(1000 / portTICK_PERIOD_MS);
}