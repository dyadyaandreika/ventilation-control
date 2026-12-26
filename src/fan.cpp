#include "fan.h"
#include "pins.h"
#include "settings.h"
#include "relays.h"
#include <esp_arduino_version.h>

// Совместимость ШИМ: Arduino core 2.x и 3.x
#define FAN_PWM_CHANNEL 0

static int speed = 0;

static void pwmSetup() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PWM_FAN_PIN, 5000, 8);
#else
  ledcSetup(FAN_PWM_CHANNEL, 5000, 8);
  ledcAttachPin(PWM_FAN_PIN, FAN_PWM_CHANNEL);
#endif
}

static void pwmWrite(int duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PWM_FAN_PIN, duty);
#else
  ledcWrite(FAN_PWM_CHANNEL, duty);
#endif
}

void fanInit() {
  pwmSetup();
  fanSet(0);
}

void fanSet(int percent) {
  percent = constrain(percent, 0, 100);
  int powerIdx = relayIndexByRole(RELAY_FAN_POWER);
  if (percent > 0) {
    if (powerIdx >= 0 && !relayGet(powerIdx)) {
      relaySet(powerIdx, true);
      delay(100);   // сначала питание вентилятора, потом ШИМ
    }
    speed = percent;
    pwmWrite(map(speed, 0, 100, 0, 255));
  } else {
    speed = 0;
    pwmWrite(0);
    if (powerIdx >= 0) relaySet(powerIdx, false);
  }
}

int fanGet() { return speed; }