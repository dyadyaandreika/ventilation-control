#include "sensors.h"
#include "pins.h"
#include "settings.h"
#include "logger.h"
#include "gotify.h"
#include <OneWire.h>
#include <DallasTemperature.h>
#include <math.h>
#include <string.h>

static OneWire oneWire(ONE_WIRE_BUS);
static DallasTemperature ds(&oneWire);

static float temps[MAX_SENSORS] = {0};
static bool found[MAX_SENSORS] = {false};
static int count = 0;
static uint8_t detRom[MAX_SENSORS][8] = {{0}};

static unsigned long lastRequest = 0;
static unsigned long convStart = 0;
static bool convPending = false;
static const unsigned long TEMP_INTERVAL = 2000;
static const unsigned long CONV_MS = 800;   // преобразование DS18B20, 12 бит

static uint8_t sensorErrorCount[MAX_SENSORS] = {0};
// Пороги с гистерезисом: помехи от коммутации реле дают короткие серии -127.
// 6 ошибок (~12 с) — потеря; 2 хороших подряд — возврат. Уведомления троттлятся.
static const uint8_t ERRORS_BEFORE_LOST = 6;
static uint8_t sensorGoodCount[MAX_SENSORS] = {0};
static const uint8_t GOOD_BEFORE_BACK = 2;
static bool everFound[MAX_SENSORS] = {false};  // датчик хоть раз выходил на связь после загрузки
static unsigned long lastLostNotify[MAX_SENSORS] = {0};
static const unsigned long NOTIFY_THROTTLE_MS = 120000;
// Если ВСЕ датчики молчат слишком долго — шина OneWire могла залипнуть
// (помеха/незавершённая конверсия). Лечится пересканированием шины,
// раньше для этого требовалась перезагрузка по питанию.
static uint8_t busErrorCycles = 0;
static const uint8_t BUS_ERRORS_RESCAN = 8;   // ~16 с без единого валидного чтения
static bool rescanNeeded = false;             // отвал любого датчика — освежить адреса

// Фильтр без усреднения: одиночные выбросы отбраковываются подтверждением.
// Скачок > JUMP °C принимается только если следующее чтение его подтверждает
// (в пределах CONFIRM °C) — реальное изменение погоды проходит за 1 цикл (2 с).
static const float JUMP = 5.0f;
static const float CONFIRM = 2.0f;
static bool candValid[MAX_SENSORS] = {false};
static float candValue[MAX_SENSORS] = {0};

// slot привязки для обнаруженного датчика i: ROM из bind, иначе позиционный слот i
static int slotForDetected(int i) {
  for (int j = 0; j < MAX_SENSORS; j++) {
    uint8_t rom[8];
    settingsBindRom((uint8_t)j, rom);
    if (rom[0] != 0 && memcmp(rom, detRom[i], 8) == 0) return j;
  }
  uint8_t rom[8];
  settingsBindRom((uint8_t)i, rom);
  if (rom[0] == 0) return i;      // слот не привязан — позиционное поведение
  return -1;                       // ROM физический, но ни к одному слоту не привязан
}

static float slotOffset(int slot) {
  float off;
  settingsLock();
  off = (slot < 2) ? cfg.sensor_offset[slot] : cfg.sensor3_offset;
  settingsUnlock();
  return off;
}

uint8_t sensorRoleFor(int idx) {   // роль обнаруженного датчика по индексу шины
  int slot = slotForDetected(idx);
  return (slot >= 0) ? settingsBindRole((uint8_t)slot) : SENSOR_UNUSED;
}

int sensorIndexByRole(uint8_t role) {  // индекс обнаруженного датчика с нужной ролью
  if (role == SENSOR_UNUSED) return -1;
  for (int i = 0; i < count; i++) {
    if (found[i] && sensorRoleFor(i) == role) return i;
  }
  for (int i = 0; i < count; i++) {   // ещё не отчитавшийся, но привязанный
    if (sensorRoleFor(i) == role) return i;
  }
  return -1;
}

float sensorOffsetFor(int idx) {   // калибровка обнаруженного датчика
  int slot = slotForDetected(idx);
  return (slot >= 0) ? slotOffset(slot) : 0.0f;
}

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

  for (int i = 0; i < count; i++) {
    uint8_t addr[8];
    if (!ds.getAddress(addr, i)) {
      LOGW("Датчик %d: не удалось прочитать ROM", i + 1);
      continue;
    }
    memcpy(detRom[i], addr, 8);
    int slot = slotForDetected(i);
    if (slot < 0) {
      // новый ROM — занять первый пустой слот (роль миграцией уже проставлена)
      for (int j = 0; j < MAX_SENSORS; j++) {
        uint8_t r[8];
        settingsBindRom((uint8_t)j, r);
        if (r[0] == 0) { settingsSetBind((uint8_t)j, addr, settingsBindRole((uint8_t)j)); slot = j; break; }
      }
    }
    if (slot >= 0)
      LOGI("Датчик %d: ROM %02X%02X%02X%02X%02X%02X%02X%02X -> слот %d, роль %s",
           i + 1, addr[0], addr[1], addr[2], addr[3], addr[4], addr[5], addr[6], addr[7],
           slot + 1, sensorRoleName(settingsBindRole((uint8_t)slot)));
  }

  // found=false до первого успешного измерения — иначе стартует с 0°C
  for (int i = 0; i < MAX_SENSORS; i++) {
    found[i] = false;
    sensorErrorCount[i] = 0;
    sensorGoodCount[i] = 0;
    lastLostNotify[i] = 0;
    candValid[i] = false;
    candValue[i] = 0;
  }
  busErrorCycles = 0;
}

// Полное перечитывание шины: адреса, счётчик, состояние. Лечит и «залипание»
// после EMI, и сдвиг кэша адресов при отвале, и возврат датчика.
static void rescanBus(const char* reason) {
  LOGW("OneWire: %s — пересканирование шины", reason);
  ds.begin();
  int newCount = ds.getDeviceCount();
  if (newCount > MAX_SENSORS) newCount = MAX_SENSORS;
  memset(detRom, 0, sizeof(detRom));
  for (int i = 0; i < newCount; i++) {
    uint8_t addr[8];
    if (ds.getAddress(addr, i)) memcpy(detRom[i], addr, 8);
  }
  count = newCount;
  for (int i = 0; i < MAX_SENSORS; i++) {
    found[i] = false;
    sensorErrorCount[i] = 0;
    sensorGoodCount[i] = 0;
    candValid[i] = false;
  }
  LOGI("OneWire: найдено %d после пересканирования", count);
}

static unsigned long nextEmptyTry = 0;
static unsigned long lastRediscover = 0;

void sensorsTick() {
  if (count == 0) {
    // шина пуста (полный отвал/EMI) — искать заново каждую минуту
    if ((long)(millis() - nextEmptyTry) >= 0) {
      nextEmptyTry = millis() + 60000UL;
      rescanBus("датчики не найдены");
    }
    return;
  }
  // не все слоты заняты — раз в 5 мин проверять, не вернулся ли датчик
  if (count < MAX_SENSORS) {
    if ((long)(millis() - lastRediscover) >= 0) {
      lastRediscover = millis() + 300000UL;
      rescanBus("плановое обнаружение");
      return;
    }
  } else {
    lastRediscover = millis();
  }

  if (millis() - lastRequest > TEMP_INTERVAL) {
    lastRequest = millis();
    ds.requestTemperatures();
    convStart = millis();
    convPending = true;
  }

  if (convPending && millis() - convStart >= CONV_MS) {
    convPending = false;
    bool anyValid = false;
    for (int i = 0; i < count; i++) {
      float t = ds.getTempCByIndex(i);
      // -127 = нет устройства; ровно 85.0 = стартовое значение после сброса питания
      bool ok = (t != DEVICE_DISCONNECTED_C && t > -55.0f && t < 125.0f
                 && !(fabsf(t - 85.0f) < 0.0625f));

      if (!ok) {
        sensorErrorCount[i]++;
        sensorGoodCount[i] = 0;
        if (sensorErrorCount[i] >= ERRORS_BEFORE_LOST && found[i]) {
          found[i] = false;
          candValid[i] = false;
          LOGW("Датчик %d: потерян (%.1f, %u ошибок подряд)", i + 1, t, sensorErrorCount[i]);
          if (millis() - lastLostNotify[i] > NOTIFY_THROTTLE_MS) {
            lastLostNotify[i] = millis();
            gotifyNotify(NOTIFY_ALARMS, 6, "Датчик потерян", "Датчик температуры %d не отвечает", i + 1);
          }
          rescanNeeded = true;   // перечитать адреса:DallasTemperature кэширует список —
                                 // при отвале чтения могут «съезжать» на чужой scratchpad
        }
        continue;
      }
      sensorErrorCount[i] = 0;
      anyValid = true;
      sensorGoodCount[i]++;
      if (!found[i] && sensorGoodCount[i] >= GOOD_BEFORE_BACK) {
        if (everFound[i]) {
          LOGI("Датчик %d: восстановлен", i + 1);
          gotifyNotify(NOTIFY_ALARMS, 4, "Датчик восстановлен", "Датчик температуры %d снова отвечает", i + 1);
        } else {
          LOGI("Датчик %d: найден", i + 1);  // первичное обнаружение после старта — не «восстановление»
        }
      }

      int slot = slotForDetected(i);
      float v = t + (slot >= 0 ? slotOffset(slot) : 0.0f);

      if (!found[i]) {
        if (sensorGoodCount[i] < GOOD_BEFORE_BACK) continue;  // возврат только после серии хороших
        temps[i] = v;
        found[i] = true;
        everFound[i] = true;
        candValid[i] = false;
      } else if (fabsf(v - temps[i]) <= JUMP) {
        temps[i] = v;          // нормальное изменение — принимаем сразу, без сглаживания
        candValid[i] = false;
      } else if (candValid[i] && fabsf(v - candValue[i]) <= CONFIRM) {
        temps[i] = v;          // выброс подтверждён следующим чтением — реальное изменение
        candValid[i] = false;
      } else {
        candValue[i] = v;      // ждём подтверждения следующего цикла
        candValid[i] = true;
        LOGD("Датчик %d: скачок %.1f (текущая %.1f) — ждём подтверждения", i + 1, v, temps[i]);
      }
    }

    // восстановление залипшей шины / освежение адресов после отвала —
    // без перезагрузки питания
    busErrorCycles = anyValid ? 0 : (uint8_t)(busErrorCycles + 1);
    if (rescanNeeded || busErrorCycles >= BUS_ERRORS_RESCAN) {
      rescanNeeded = false;
      busErrorCycles = 0;
      rescanBus("отвал/зависание — сброс кэша адресов");
    }
  }
}

float sensorTemp(int i)    { return (i >= 0 && i < MAX_SENSORS) ? temps[i] : 0.0f; }
bool sensorPresent(int i)  { return (i >= 0 && i < MAX_SENSORS) ? found[i] : false; }
int sensorCount()          { return count; }
void sensorDetRom(int i, uint8_t out[8]) {
  memset(out, 0, 8);
  if (i >= 0 && i < MAX_SENSORS) memcpy(out, detRom[i], 8);
}
