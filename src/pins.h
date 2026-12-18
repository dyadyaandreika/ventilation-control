#pragma once

// ======================================================
//  РАСПИНИРОВКА ESP32-S3-DevKitC-1
//  Занято: 1-3 (энкодер), 8-9 (I2C), 10-13 (реле),
//          14 (ШИМ), 15 (OneWire), 4-5 (концевики, этап 2)
//  Не занимать: 0, 19, 20 (USB), 26-32 (flash), 45, 46
// ======================================================

// I2C — LCD 16x2 (PCF8574, автоскан адреса)
#define I2C_SDA_PIN 8
#define I2C_SCL_PIN 9

// Энкодер EC11
#define ENC_CLK_PIN 2
#define ENC_DT_PIN  3
#define ENC_SW_PIN  1

// Реле (активный LOW)
#define RELAY_PIN_1 10
#define RELAY_PIN_2 11
#define RELAY_PIN_3 12
#define RELAY_PIN_4 13
#define RELAY_COUNT 4

// ШИМ вентилятора
#define PWM_FAN_PIN 14

// Шина DS18B20
#define ONE_WIRE_BUS 15

// Концевики клапана (сухие контакты на GND, INPUT_PULLUP)
#define LIMIT_OPEN_PIN   4
#define LIMIT_CLOSED_PIN 5