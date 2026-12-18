#include "sensors.h"
#include "pins.h"
#include "settings.h"
#include "logger.h"
#include "gotify.h"
#include <OneWire.h>
#include <DallasTemperature.h>

static OneWire oneWire(ONE_WIRE_BUS);
static DallasTemperature ds(&oneWire);

static float temps[MAX_SENSORS] = {0.0f, 0.0f};
static bool found[MAX_SENSORS] = {false, false};
static int count = 0;

static unsigned long lastRequest = 0;
static unsigned long convStart = 0;
static bool convPending = false;
static const unsigned long TEMP_INTERVAL = 2000;
static const unsigned long CONV_MS = 800;   // преобразование DS18B20, 12 бит

void sensorsInit() {
  bool enabled;
  settingsLock();
  enabled = cfg.sensors_enabled;
  settingsUnlock();
  if (!enabled) {
    LOGI("Датчики: отключены в настройках");
    return;
  }
  ds.begin();
  ds.setWaitForConversion(false);   // не блокировать опрос энкодера
  count = ds.getDeviceCount();
  if (count > MAX_SENSORS) count = MAX_SENSORS;
  LOGI("DS18B20: найдено %d", count);
  // found=false до первого успешного измерения: иначе EMA стартует с 0°C
  // и температура «растёт» от заниженной к реальной первые ~20 с
  for (int i = 0; i < count; i++) found[i] = false;
}

void sensorsTick() {
  if (count == 0) return;

  if (millis() - lastRequest > TEMP_INTERVAL) {
    lastRequest = millis();
    ds.requestTemperatures();
    convStart = millis();
    convPending = true;
  }

  if (convPending && millis() - convStart >= CONV_MS) {
    convPending = false;
    for (int i = 0; i < count; i++) {
      float t = ds.getTempCByIndex(i);
      // 85.0 — стартовое значение DS18B20 после сброса питания, не измерение
      bool ok = (t != DEVICE_DISCONNECTED_C && t > -55.0f && t < 125.0f && t != 85.0f);
      if (ok) {
        float off;
        settingsLock();
        off = cfg.sensor_offset[i];
        settingsUnlock();
        float v = t + off;
        temps[i] = found[i] ? temps[i] + 0.3f * (v - temps[i]) : v;
      } else if (found[i]) {
        LOGW("Датчик %d: потерян (%.1f)", i + 1, t);
        gotifyNotify(NOTIFY_ALARMS, 6, "Датчик потерян", "Датчик температуры %d не отвечает", i + 1);
      }
      found[i] = ok;
    }
  }
}

float sensorTemp(int i)    { return (i >= 0 && i < MAX_SENSORS) ? temps[i] : 0.0f; }
bool sensorPresent(int i)  { return (i >= 0 && i < MAX_SENSORS) ? found[i] : false; }
int sensorCount()          { return count; }