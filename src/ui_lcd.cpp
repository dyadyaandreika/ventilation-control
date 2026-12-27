#include "ui_lcd.h"
#include "pins.h"
#include "settings.h"
#include "logger.h"
#include "sensors.h"
#include "relays.h"
#include "fan.h"
#include "encoder_input.h"
#include "wifi_manager.h"
#include "automation.h"
#include "damper.h"
#include "heater.h"
#include "alarms.h"
#include "update_check.h"
#include "timesync.h"
#include <Wire.h>
#include <WiFi.h>
#include <LiquidCrystal_I2C.h>
#include <time.h>

#ifndef FW_VERSION
#define FW_VERSION "dev"
#endif
#ifndef FW_VERSION_SHORT
#define FW_VERSION_SHORT FW_VERSION
#endif
#ifndef FW_BUILD_TS
#define FW_BUILD_TS ""
#endif

static LiquidCrystal_I2C* lcd = nullptr;

static const char* menuItems[] = {
  "Mode",
  "Fan Speed",
  "Damper",
  "Heater",
  "Relay test",
  "Errors",
  "Season",
  "Web",
  "API",
  "Info"
};
static const int ITEMS_COUNT = 10;
static int currentItem = 0;
static unsigned long lastRefresh = 0;
static bool srvShown = false;   // текущее состояние маркера *SRV* на строке меню

bool uiLcdPresent() { return lcd != nullptr; }

static uint8_t scanI2CAddress() {
  for (uint8_t addr = 0x20; addr < 0x40; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) return addr;
  }
  return 0;
}

static const char* damperAbbrev() {
  switch (damperGetState()) {
    case DAMPER_CLOSED:  return "CL";
    case DAMPER_OPEN:    return "OP";
    case DAMPER_OPENING: return "->";
    case DAMPER_CLOSING: return "<-";
    default:             return "!!";
  }
}

static bool statusPhase = false;
static unsigned long clockUntil = 0;   // окно показа часов на главном экране
static unsigned long nextClock = 0;
static unsigned long lastActivity = 0;
static bool backlightOn = true;

// Неблокирующее отображение сообщений (вместо delay)
enum class MsgState : uint8_t { NONE = 0, SHOWING };
static MsgState msgState = MsgState::NONE;
static bool msgDirty = false;   // нарисовать один раз, не перерисовывать каждый тик (мерцание)
static unsigned long msgUntil = 0;
static char msgLine1[17];
static char msgLine2[17];

static void showMsg(const char* line1, const char* line2, unsigned long duration_ms) {
  strlcpy(msgLine1, line1, sizeof(msgLine1));
  strlcpy(msgLine2, line2, sizeof(msgLine2));
  msgState = MsgState::SHOWING;
  msgDirty = true;
  msgUntil = millis() + duration_ms;
}

static void lcdActivity() {
  lastActivity = millis();
  if (lcd && !backlightOn) {
    lcd->backlight();
    backlightOn = true;
  }
}

// Строка 1: блокирующие ошибки > часы > чередование температуры <-> статус
static void refreshLine1() {
  if (!lcd) return;
  AlarmItem al[4];
  int n = alarmsCollect(al, 4);
  lcd->setCursor(0, 1);
  if (n > 0 && al[0].blocking) {
    lcd->print("!! ");
    lcd->print(alarmLcdText(al[0]));
    lcd->print("   ");
    return;
  }
  if (millis() < clockUntil) {
    time_t now = time(nullptr);
    struct tm t;
    localtime_r(&now, &t);
    char buf[17];
    snprintf(buf, sizeof(buf), "%02d:%02d  %02d.%02d.%02d",
             t.tm_hour, t.tm_min, t.tm_mday, t.tm_mon + 1, (t.tm_year + 1900) % 100);
    lcd->print(buf);
    return;
  }
  if (statusPhase) {
    uint8_t mode;
    settingsLock();
    mode = cfg.mode;
    settingsUnlock();
    // строка статуса + сезон: W(зима)/S(лето); ровно 16 символов, без переполнения на строку 2
    char l[17];
    snprintf(l, sizeof(l), "%s F%d D%s H%u %c",
             mode == MODE_AUTO ? "AUT" : mode == MODE_MANUAL ? "MAN" : "OFF",
             fanGet(), damperAbbrev(), heaterGet(), automationWinterActive() ? 'W' : 'S');
    lcd->print(l);
    for (uint8_t n = strlen(l); n < 16; n++) lcd->print(' ');
  } else {
    int si = sensorIndexByRole(SENSOR_SUPPLY);
    int oi = sensorIndexByRole(SENSOR_OUTLET);
    if (si >= 0 && sensorPresent(si)) { lcd->print("P:"); lcd->print(sensorTemp(si), 1); }
    else lcd->print("P:---");
    lcd->print(" ");
    if (oi >= 0 && sensorPresent(oi)) { lcd->print("O:"); lcd->print(sensorTemp(oi), 1); }
    else lcd->print("O:---");
    lcd->print("   ");
  }
}

void uiLcdShowMain() {
  if (!lcd) return;
  lcd->clear();
  lcd->setCursor(0, 0);
  lcd->print(">");
  lcd->print(menuItems[currentItem]);
  bool bypass;
  settingsLock();
  bypass = cfg.service_bypass;
  settingsUnlock();
  if (bypass) {
    lcd->setCursor(11, 0);
    lcd->print("*SRV*");
  }
  srvShown = bypass;
  refreshLine1();
}

// Универсальное подменю выбора: вращение — курсор, клик — выбор, длинное — выход
static int selectSubmenu(const char* title, const char* const* opts, int count, int cur) {
  if (cur < 0) cur = 0;
  if (cur >= count) cur = count - 1;
  lcd->clear();
  lcd->setCursor(0, 0);
  lcd->print(title);
  lcd->setCursor(0, 1);
  lcd->print(">");
  lcd->print(opts[cur]);
  encClickTake();
  encLongTake();
  encoderRead();
  while (true) {
    int d = encoderRead();
    if (d != 0) {
      lcdActivity();
      cur -= d;
      if (cur < 0) cur = count - 1;
      if (cur >= count) cur = 0;
      lcd->setCursor(0, 1);
      lcd->print(">");
      lcd->print(opts[cur]);
      lcd->print("   ");
    }
    encoderButtonTick();
    if (encPressed()) lcdActivity();
    if (encClickTake()) return cur;
    if (encLongTake()) return -1;
    vTaskDelay(5 / portTICK_PERIOD_MS);
  }
}

static void showLocked() {
  showMsg("Only in MANUAL", "", 1500);
}

static void fanSpeedMenu() {
  int target = fanGet();
  lcd->clear();
  lcd->setCursor(0, 0);
  lcd->print("FAN SPEED");
  lcd->setCursor(0, 1);
  lcd->print("Speed: ");
  lcd->print(target);
  lcd->print("%    ");
  encClickTake();
  encLongTake();
  encoderRead();

  while (true) {
    int delta = encoderRead();
    if (delta != 0) {
      lcdActivity();
      target = constrain(target + delta * 5, 0, 100);
      automationFanRequest(target);
      lcd->setCursor(0, 1);
      lcd->print("Speed: ");
      lcd->print(target);
      lcd->print("%    ");
    }
    encoderButtonTick();
    if (encPressed()) lcdActivity();
    if (encClickTake()) {
      target = target > 0 ? 0 : 50;
      automationFanRequest(target);
      lcd->setCursor(0, 1);
      lcd->print("Speed: ");
      lcd->print(target);
      lcd->print("%    ");
    }
    if (encLongTake()) break;
    vTaskDelay(5 / portTICK_PERIOD_MS);
  }
}

// Список всех аварий: вращение — листать, клик/длинное — выход
static void showErrors() {
  AlarmItem list[12];
  int n = alarmsCollect(list, 12);
  if (n == 0) {
    showMsg("No errors", "", 1500);
    return;
  }
  int cur = 0;
  auto draw = [&]() {
    lcd->clear();
    lcd->setCursor(0, 0);
    lcd->print(list[cur].blocking ? "!" : " ");
    lcd->print(cur + 1);
    lcd->print("/");
    lcd->print(n);
    lcd->print(list[cur].blocking ? " BLOCKING" : " info");
    lcd->setCursor(0, 1);
    lcd->print(alarmLcdText(list[cur]));
  };
  draw();
  encClickTake();
  encLongTake();
  encoderRead();
  while (true) {
    int d = encoderRead();
    if (d != 0) {
      lcdActivity();
      cur -= d;
      if (cur < 0) cur = n - 1;
      if (cur >= n) cur = 0;
      draw();
    }
    encoderButtonTick();
    if (encPressed()) lcdActivity();
    if (encClickTake()) break;
    if (encLongTake()) break;
    vTaskDelay(5 / portTICK_PERIOD_MS);
  }
}

// Info: страницы IP/FW, UPTIME, BUILD — вращение листает, клик/длинное выход
static void showInfo() {
  const int PAGES = 4;
  int page = 0;
  auto draw = [&]() {
    lcd->clear();
    lcd->setCursor(0, 0);
    if (page == 0) {
      lcd->print(wifiConnected() ? WiFi.localIP().toString() : wifiStatusText());
      lcd->setCursor(0, 1);
      lcd->print("FW:");
      lcd->print(FW_VERSION_SHORT);
    } else if (page == 1) {
      lcd->print("UPTIME");
      lcd->setCursor(0, 1);
      unsigned long s = millis() / 1000;
      char buf[17];
      snprintf(buf, sizeof(buf), "%lud %02lu:%02lu:%02lu",
               s / 86400, (s % 86400) / 3600, (s % 3600) / 60, s % 60);
      lcd->print(buf);
    } else if (page == 2) {
      lcd->print("BUILD");
      lcd->setCursor(0, 1);
      char buf[17];
      strlcpy(buf, FW_BUILD_TS, sizeof(buf));
      lcd->print(buf);
    } else {
      // страница обновлений
      if (updateAvailable()) {
        lcd->print("* UPDATE READY *");
        lcd->setCursor(0, 1);
        lcd->print(updateServerVersion());
      } else {
        lcd->print("UPDATE: latest");
      }
    }
  };
  draw();
  encClickTake();
  encLongTake();
  encoderRead();
  while (true) {
    int d = encoderRead();
    if (d != 0) {
      lcdActivity();
      page -= d;
      if (page < 0) page = PAGES - 1;
      if (page >= PAGES) page = 0;
      draw();
    }
    encoderButtonTick();
    if (encPressed()) lcdActivity();
    if (encClickTake()) break;
    if (encLongTake()) break;
    vTaskDelay(5 / portTICK_PERIOD_MS);
  }
}

void uiLcdInit() {
  bool enabled;
  settingsLock();
  enabled = cfg.lcd_enabled;
  settingsUnlock();
  if (!enabled) {
    LOGI("LCD: отключён в настройках");
    return;
  }

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  yield();   // не блокируем Core, даём lwIP подышать
  uint8_t addr = scanI2CAddress();
  if (addr == 0) {
    LOGW("LCD: не найден на I2C, работаем без дисплея");
    return;
  }
  LOGI("LCD: адрес 0x%02X", addr);
  lcd = new LiquidCrystal_I2C(addr, 16, 2);
  lcd->init();
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);   // init() может сбить пины Wire
  lcd->backlight();
  lcd->clear();
  lcd->setCursor(0, 0);
  lcd->print("Ventilation Ctrl");
  lcd->setCursor(0, 1);
  lcd->print(FW_VERSION_SHORT);
  delay(1500);
  uiLcdShowMain();
}

void uiLcdTick() {
  // Неблокирующее отображение сообщений
  if (msgState == MsgState::SHOWING && millis() >= msgUntil) {
    msgState = MsgState::NONE;
    uiLcdShowMain();
  }
  if (msgState == MsgState::SHOWING && lcd) {
    if (msgDirty) {
      msgDirty = false;
      lcd->clear();
      lcd->setCursor(0, 0);
      lcd->print(msgLine1);
      if (msgLine2[0]) {
        lcd->setCursor(0, 1);
        lcd->print(msgLine2);
      }
    }
    return;
  }

  int delta = encoderRead();
  if (delta != 0 && lcd) {
    lcdActivity();
    clockUntil = 0;
    currentItem -= delta;
    if (currentItem < 0) currentItem = ITEMS_COUNT - 1;
    if (currentItem >= ITEMS_COUNT) currentItem = 0;
    uiLcdShowMain();
  }

  if (lcd) {
    if (encPressed()) lcdActivity();
    uint16_t blTimeout;
    settingsLock();
    blTimeout = cfg.lcd_backlight_timeout_s;
    settingsUnlock();
    if (blTimeout == 0 && !backlightOn) {
      lcd->backlight();
      backlightOn = true;
    }
    if (blTimeout > 0 && backlightOn && millis() - lastActivity > (unsigned long)blTimeout * 1000UL) {
      lcd->noBacklight();
      backlightOn = false;
    }
  }

  if (lcd) {
    bool clockOn;
    uint16_t clockPeriod;
    settingsLock();
    clockOn = cfg.lcd_clock_enabled;
    clockPeriod = cfg.lcd_clock_period_s;
    settingsUnlock();
    if (clockOn && timeSynced() && (long)(millis() - nextClock) >= 0) {
      nextClock = millis() + (unsigned long)clockPeriod * 1000UL;
      clockUntil = millis() + 3000;
      refreshLine1();
    }
  }

  if (lcd && millis() - lastRefresh > 2000) {
    lastRefresh = millis();
    statusPhase = !statusPhase;
    refreshLine1();
    // маркер сервисного режима обновляем и без навигации (обход могли переключить из веб/MQTT)
    bool bypass;
    settingsLock();
    bypass = cfg.service_bypass;
    settingsUnlock();
    if (bypass != srvShown) {
      srvShown = bypass;
      lcd->setCursor(11, 0);
      lcd->print(bypass ? "*SRV*" : "     ");
    }
  }

  if (encClickTake()) {
    if (!lcd) return;
    lcdActivity();
    uint8_t mode;
    settingsLock();
    mode = cfg.mode;
    settingsUnlock();

    switch (currentItem) {
      case 0: {
        const char* opts[] = {"OFF", "MANUAL", "AUTO"};
        int sel = selectSubmenu("MODE", opts, 3, mode);
        if (sel >= 0) automationSetMode((uint8_t)sel);
        break;
      }
      case 1:
        if (mode != MODE_MANUAL) showLocked();
        else fanSpeedMenu();
        break;
      case 2: {
        if (mode != MODE_MANUAL) { showLocked(); break; }
        int idx = relayIndexByRole(RELAY_DAMPER);
        const char* opts[] = {"Close", "Open"};
        int sel = selectSubmenu("DAMPER", opts, 2, (idx >= 0 && relayGet(idx)) ? 1 : 0);
        if (sel >= 0) automationDamperRequest(sel == 1);
        break;
      }
      case 3: {
        if (mode != MODE_MANUAL) { showLocked(); break; }
        const char* opts[] = {"Off", "Stage 1", "Stage 2"};
        int sel = selectSubmenu("HEATER", opts, 3, heaterGet());
        if (sel >= 0) {
          automationHeatRequest((uint8_t)sel);
          if (sel > 0 && automationHeatBlockReason()) {
            showMsg("BLOCKED:", automationHeatBlockReason(), 1500);
          }
        }
        break;
      }
      case 4: {
        const char* opts[] = {"R1", "R2", "R3", "R4"};
        int sel = selectSubmenu("RELAY TEST", opts, RELAY_COUNT, 0);
        if (sel >= 0) {
          uint8_t role;
          settingsLock();
          role = cfg.relay_role[sel];
          settingsUnlock();
          if (role == RELAY_DAMPER) automationDamperRequest(!relayGet(sel));
          else relayToggle(sel);
        }
        break;
      }
      case 5:
        showErrors();
        break;
      case 6: {
        bool winterNow = automationWinterActive();
        uint8_t sm;
        settingsLock();
        sm = cfg.season_mode;
        settingsUnlock();
        const char* opts[] = {"Auto", "Winter", "Summer"};
        int sel = selectSubmenu("SEASON", opts, 3, sm);
        if (sel >= 0) automationSetSeason((uint8_t)sel);
        break;
      }
      case 7: {
        bool webOn;
        settingsLock();
        webOn = cfg.web_enabled;
        settingsUnlock();
        const char* opts[] = {"OFF", "ON"};
        int sel = selectSubmenu("WEB UI", opts, 2, webOn ? 1 : 0);
        if (sel >= 0 && (sel == 1) != webOn) {
          settingsLock();
          cfg.web_enabled = (sel == 1);
          settingsUnlock();
          settingsSave();
          LOGI("Веб-интерфейс: %s (LCD)", sel == 1 ? "включён" : "выключен");
        }
        break;
      }
      case 8: {
        bool apiOn;
        settingsLock();
        apiOn = cfg.api_control_enabled;
        settingsUnlock();
        const char* opts[] = {"OFF", "ON"};
        int sel = selectSubmenu("API CONTROL", opts, 2, apiOn ? 1 : 0);
        if (sel >= 0 && (sel == 1) != apiOn) {
          settingsLock();
          cfg.api_control_enabled = (sel == 1);
          settingsUnlock();
          settingsSave();
          LOGI("API управления: %s (LCD)", sel == 1 ? "включён" : "выключен");
        }
        break;
      }
      default:
        showInfo();
        break;
    }
    uiLcdShowMain();
  }

  if (encLongTake()) {
    if (!lcd) return;
    lcdActivity();
    showMsg("BACK", "", 500);
  }
}