#pragma once
#include <Arduino.h>

// MQTT + Home Assistant Discovery (PubSubClient)
void mqttInit();
void mqttTick();
bool mqttConnected();
bool mqttEnabled();