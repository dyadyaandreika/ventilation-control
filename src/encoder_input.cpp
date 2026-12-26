#include "encoder_input.h"
#include "pins.h"
#include "logger.h"
#include <EventButton.h>

// ======================================================
//  ЭНКОДЕР EC11 — декодирование в прерываниях по обоим каналам
// ======================================================
#define ENC_DEBUG 0   // для отладки поставить 1

class RotaryEncoder {
private:
  uint8_t pinClk, pinDt;
  volatile uint8_t state;
  volatile int32_t steps;
  static const int8_t TRANS[16];
  static RotaryEncoder* instance;
  static void isrThunk() { if (instance) instance->isr(); }
public:
  volatile unsigned long lastIsrUs;
  RotaryEncoder(uint8_t clk, uint8_t dt)
      : pinClk(clk), pinDt(dt), state(0), steps(0), lastIsrUs(0) {}

  void begin() {
    pinMode(pinClk, INPUT_PULLUP);
    pinMode(pinDt, INPUT_PULLUP);
    state = (digitalRead(pinClk) << 1) | digitalRead(pinDt);
    steps = 0;
    instance = this;
    attachInterrupt(pinClk, isrThunk, CHANGE);
    attachInterrupt(pinDt, isrThunk, CHANGE);
  }

  int read() {
    noInterrupts();
    int32_t s = steps;
    int clicks = s / 4;   // EC11: 4 перехода на один щелчок
    steps = s - clicks * 4;
    uint8_t st = state;
    interrupts();
#if ENC_DEBUG
    if (clicks != 0) Serial.printf("ENC: clicks=%d (CLK=%d DT=%d)\n", clicks, (st >> 1) & 1, st & 1);
#endif
    return clicks;
  }

private:
  void isr() {
    // EMI-шквал (например, при щелчке реле) может генерировать тысячи
    // прерываний и ловить interrupt watchdog. Реальный EC11 на макс. скорости
    // даёт фронты не чаще ~раз в 500 мкс, поэтому edges <100 мкс apart — шум.
    unsigned long now = micros();
    if (now - lastIsrUs < 100) { isrNoise++; return; }
    lastIsrUs = now;
    isrHits++;
    uint8_t s = (digitalRead(pinClk) << 1) | digitalRead(pinDt);
    steps += TRANS[(state << 2) | s];
    state = s;
  }
public:
  static volatile uint32_t isrHits;
  static volatile uint32_t isrNoise;
};

const int8_t RotaryEncoder::TRANS[16] = {
    0, -1,  1,  0,
    1,  0,  0, -1,
   -1,  0,  0,  1,
    0,  1, -1,  0
};

RotaryEncoder* RotaryEncoder::instance = nullptr;
volatile uint32_t RotaryEncoder::isrHits = 0;
volatile uint32_t RotaryEncoder::isrNoise = 0;
static RotaryEncoder encoder(ENC_CLK_PIN, ENC_DT_PIN);
static EventButton encoderButton(ENC_SW_PIN);

static volatile int32_t position = 0;
static volatile int lastDelta = 0;
static volatile bool swPressed = false;
static volatile bool clickFlag = false;
static volatile bool longFlag = false;

static void onButton(InputEventType et, EventButton&) {
  if (et == InputEventType::PRESSED) {
    swPressed = true;
  } else if (et == InputEventType::RELEASED) {
    swPressed = false;
  } else if (et == InputEventType::CLICKED) {
    clickFlag = true;
    LOGD("Энкодер: клик");
  } else if (et == InputEventType::LONG_CLICKED) {
    longFlag = true;
    LOGD("Энкодер: длинное нажатие");
  }
}

void encoderInit() {
  encoder.begin();
  encoderButton.begin();
  encoderButton.setCallback(onButton);
}

int encoderRead() {
  int d = encoder.read();
  if (d != 0) {
    position += d;
    lastDelta = d;
  }
  return d;
}

void encoderButtonTick() { encoderButton.update(); }

bool encClickTake() {
  if (!clickFlag) return false;
  clickFlag = false;
  return true;
}

bool encLongTake() {
  if (!longFlag) return false;
  longFlag = false;
  return true;
}

bool encPressed()      { return swPressed; }
int32_t encPosition()  { return position; }
int encLastDelta()     { return lastDelta; }

uint32_t encIsrHits()  { return RotaryEncoder::isrHits; }
uint32_t encIsrNoise() { return RotaryEncoder::isrNoise; }
uint8_t encClkLevel()  { return digitalRead(ENC_CLK_PIN); }
uint8_t encDtLevel()   { return digitalRead(ENC_DT_PIN); }