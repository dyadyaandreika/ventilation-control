#pragma once
// ======================================================
//  ОПЦИОНАЛЬНЫЙ локальный файл со значениями по умолчанию.
//  Скопируйте в secrets.h (в .gitignore) и заполните,
//  если хотите зашить свои значения в прошивку.
//  Без него дефолты нейтральные: первый старт — точка доступа
//  Ventilation-Setup, настройка сети и сервисов через веб.
// ======================================================
#define DEF_WIFI_SSID   ""
#define DEF_WIFI_PASS   ""
#define DEF_AP_SSID     "Ventilation-Setup"
#define DEF_AP_PASS     "12345678"
#define DEF_MQTT_SERVER ""
#define DEF_MQTT_USER   ""
#define DEF_MQTT_PASS   ""
#define DEF_SYSLOG_IP   ""
#define DEF_OTA_PASS    "changeme123"
