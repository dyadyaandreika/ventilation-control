#pragma once
#include <Arduino.h>

// ======================================================
//  МИНИ-ЗАМЕНА БИБЛИОТЕКИ EventButton
//  API совместим с вызовами в скетче:
//  EventButton btn(pin); btn.begin(); btn.setCallback(cb); btn.update();
//  События: PRESSED, RELEASED, CLICKED, LONG_CLICKED
// ======================================================

enum class InputEventType {
    PRESSED,
    RELEASED,
    CLICKED,
    LONG_CLICKED,
};

class EventButton;
typedef void (*EventButtonCallback)(InputEventType, EventButton&);

#define BTN_DEBOUNCE_MS  50    // дебаунс контактов
#define BTN_CLICK_MS     500   // короче = CLICKED
#define BTN_LONG_MS      1000  // длинное нажатие

class EventButton {
public:
    EventButton(uint8_t pin, bool activeLow = true)
        : _pin(pin), _activeLow(activeLow), _cb(nullptr),
          _state(false), _lastRaw(false), _longFired(false),
          _lastChange(0), _pressTime(0) {}

    void begin() {
        pinMode(_pin, _activeLow ? INPUT_PULLUP : INPUT_PULLDOWN);
        _lastRaw = readRaw();
        _state   = _lastRaw;
        _lastChange = millis();
    }

    void setCallback(EventButtonCallback cb) { _cb = cb; }

    bool isPressed() const { return _state; }

    void update() {
        bool raw = readRaw();
        unsigned long now = millis();

        // контакт дребезжит / изменился — перезапускаем отсчёт дебаунса
        if (raw != _lastRaw) {
            _lastRaw = raw;
            _lastChange = now;
            return;
        }
        if (now - _lastChange < BTN_DEBOUNCE_MS) return;

        // длинное нажатие — одноразово
        if (_state && !_longFired && (now - _pressTime >= BTN_LONG_MS)) {
            _longFired = true;
            fire(InputEventType::LONG_CLICKED);
        }

        // состояние не изменилось
        if (raw == _state) return;

        // устойчивое новое состояние
        _state = raw;
        if (_state) {
            _pressTime = now;
            _longFired = false;
            fire(InputEventType::PRESSED);
        } else {
            fire(InputEventType::RELEASED);
            if (!_longFired && (now - _pressTime <= BTN_CLICK_MS)) {
                fire(InputEventType::CLICKED);
            }
        }
    }

private:
    bool readRaw() {
        bool lvl = (digitalRead(_pin) == HIGH);
        return _activeLow ? !lvl : lvl;
    }
    void fire(InputEventType e) { if (_cb) _cb(e, *this); }

    uint8_t _pin;
    bool    _activeLow;
    EventButtonCallback _cb;
    bool    _state, _lastRaw, _longFired;
    unsigned long _lastChange, _pressTime;
};