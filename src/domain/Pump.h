#pragma once

#include <Arduino.h>

class Pump final {
public:
  Pump(uint8_t pin, bool activeHigh = true) : _pin(pin), _activeHigh(activeHigh) {
    init();
  }

  bool isOn() const {
    return _state;
  }

  void turnOn() {
    setState(true);
  }

  void turnOff() {
    setState(false);
  }

  uint16_t getRateMlPerMin() const {
    return _rateMlPerMin;
  }

  void setRateMlPerMin(uint16_t mlPerMin) {
    _rateMlPerMin = mlPerMin;
  }

private:
  const uint8_t _pin;
  const bool _activeHigh;

  uint16_t _rateMlPerMin = 0;

  bool _state = false;

  void init() {
    pinMode(_pin, OUTPUT);
    digitalWrite(_pin, _activeHigh ? LOW : HIGH);
  }

  void setState(bool state) {
    if (_state == state) {
      return;
    }

    digitalWrite(_pin, state == _activeHigh ? HIGH : LOW);
    _state = state;
  }
};