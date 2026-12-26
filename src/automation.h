#pragma once
#include <Arduino.h>

// Режимы OFF/MANUAL/AUTO + супервизор безопасности (блокировки нагрева)
void automationInit();
void automationTick();

void automationSetMode(uint8_t mode);
bool automationFanRequest(int percent);     // false = запрещено режимом
bool automationDamperRequest(bool open);
bool automationHeatRequest(uint8_t stages);

uint8_t automationHeatRequested();
const char* automationHeatBlockReason();    // nullptr = не заблокирован
bool automationOverheat();
bool automationRunon();
bool automationFreeze();                    // защёлка защиты от замораживания
bool automationStuck();                     // защёлка залипшего реле нагрева
void automationForceHeat(bool on);          // climate «heat»: AUTO в обход стартового порога
bool automationForceHeatOn();
void automationFlushLast();                 // немедленная запись последнего состояния (перед перезагрузкой)
bool automationWinterActive();              // фактический сезон (учитывает авто-решение)
bool automationOutletHold();                // динамический режим: пауза нагрева по полосе выхода
void automationSetSeason(uint8_t season);   // 0 = авто, 1 = зима, 2 = лето
uint8_t automationHeatMax();                // ступеней нагрева доступно (по назначенным реле)
bool automationPurgeActive();               // сейчас идёт обязательная продувка
bool automationOutletHold();                // динамический режим: пауза нагрева по полосе выхода
bool automationVregHot();                   // перегрев стабилизатора (защёлка)