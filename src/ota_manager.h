#pragma once
#include <Arduino.h>
#include <WebServer.h>

void otaInit();
void otaTick();
bool otaBusy();
void otaRegisterRoutes(WebServer& server);