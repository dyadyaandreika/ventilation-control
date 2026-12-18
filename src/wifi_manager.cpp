#include "wifi_manager.h"
#include "settings.h"
#include "logger.h"
#include "gotify.h"
#include <WiFi.h>
#include <ESPmDNS.h>

static bool apMode = false;
static bool mdnsStarted = false;
static unsigned long lastRetry = 0;
static uint8_t failCount = 0;
static bool lastConnected = false;

static void startMDNS() {
  if (mdnsStarted) return;
  char host[32];
  settingsLock();
  strlcpy(host, cfg.hostname, sizeof(host));
  settingsUnlock();
  if (MDNS.begin(host)) {
    MDNS.addService("http", "tcp", 80);
    MDNS.addService("arduino", "tcp", 3232);
    mdnsStarted = true;
    LOGI("mDNS: %s.local", host);
  } else {
    LOGW("mDNS: ошибка запуска");
  }
}

static void startAP() {
  char apSsid[33];
  char apPass[65];
  settingsLock();
  strlcpy(apSsid, cfg.ap_ssid, sizeof(apSsid));
  strlcpy(apPass, cfg.ap_pass, sizeof(apPass));
  settingsUnlock();
  if (apPass[0] && strlen(apPass) < 8) apPass[0] = '\0';   // WPA2 требует >= 8 символов
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(apSsid, apPass[0] ? apPass : nullptr);
  apMode = true;
  LOGW("Wi-Fi: STA не подключился. AP '%s', IP %s — настройка через веб", apSsid, WiFi.softAPIP().toString().c_str());
  gotifyNotify(NOTIFY_NET, 6, "Wi-Fi: точка доступа", "Не удалось подключиться к сети. AP '%s', настройка на 192.168.4.1", apSsid);
}

void wifiInit() {
  Settings s;
  settingsLock();
  memcpy(&s, &cfg, sizeof(s));
  settingsUnlock();

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(s.hostname);
  WiFi.setTxPower(WIFI_POWER_19_5dBm);
  WiFi.begin(s.wifi_ssid, s.wifi_pass);
  LOGI("Wi-Fi: подключение к '%s'...", s.wifi_ssid);

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    delay(250);
  }

  if (WiFi.status() == WL_CONNECTED) {
    LOGI("Wi-Fi: подключено, IP %s", WiFi.localIP().toString().c_str());
    lastConnected = true;
    startMDNS();
  } else {
    startAP();
  }
}

void wifiTick() {
  bool conn = (WiFi.status() == WL_CONNECTED);
  if (conn) {
    if (!lastConnected) {
      LOGI("Wi-Fi: восстановлено, IP %s", WiFi.localIP().toString().c_str());
      gotifyNotify(NOTIFY_NET, 4, "Wi-Fi восстановлен", "IP %s", WiFi.localIP().toString().c_str());
      mdnsStarted = false;   // перезапуск mDNS после переподключения
    }
    lastConnected = true;
    startMDNS();
    failCount = 0;
    return;
  }
  if (lastConnected) {
    lastConnected = false;
    LOGW("Wi-Fi: соединение потеряно, переподключение каждые 15 с");
    gotifyNotify(NOTIFY_NET, 5, "Wi-Fi потерян", "Переподключение каждые 15 с; после 3 неудач — точка доступа");
  }
  if (millis() - lastRetry < 15000) return;
  lastRetry = millis();
  WiFi.reconnect();
  if (++failCount >= 3 && !apMode) startAP();
}

bool wifiIsAP() { return apMode; }
bool wifiConnected() { return WiFi.status() == WL_CONNECTED; }

String wifiStatusText() {
  if (WiFi.status() == WL_CONNECTED) return "STA " + WiFi.localIP().toString();
  if (apMode) return "AP " + WiFi.softAPIP().toString();
  return "нет сети";
}