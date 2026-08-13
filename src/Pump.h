#pragma once

#include <Arduino.h>
#include "Utils.h"

class Pump final {
public:
  Pump(
    uint8_t pin,
    bool enabled = false,
    uint8_t pumpingIntervalDays = 0,
    uint8_t pumpingDurationSec = 0,
    uint16_t pumpingRateMlPerMin = 0) : _pin(pin),
                                        _enabled(enabled),
                                        _pumpingIntervalDays(pumpingIntervalDays),
                                        _pumpingDurationSec(pumpingDurationSec),
                                        _pumpingRateMlPerMin(pumpingRateMlPerMin) {
    pinMode(_pin, OUTPUT);
    setPumpingState(false);
  }

  void tick() {
    const uint32_t elapsed = millis() - _pumpingStateChangedAt;

    if (_enabled && !_isPumping && elapsed >= _pumpingIntervalDays * MS_PER_DAY) {
      startPumping();
    } else if (_isPumping && elapsed >= _pumpingDurationSec * MS_PER_SECOND) {
      stopPumping();
    }
  }

  bool isPumping() const {
    return _isPumping;
  }

  void startPumping() {
    if (_isPumping) {
      return;
    }

    setPumpingState(true);
  }

  void stopPumping() {
    if (!_isPumping) {
      return;
    }

    setPumpingState(false);
  }

  uint32_t calculateTimeUntilNextPumpingMs() const {
    if (_isPumping) {
      return 0;
    }

    const uint32_t elapsed = millis() - _pumpingStateChangedAt;
    const uint32_t interval = _pumpingIntervalDays * MS_PER_DAY;

    return interval > elapsed ? interval - elapsed : 0;
  }

  uint16_t calculateDailyConsumptionMl() const {
    if (_pumpingIntervalDays == 0) {
      return 0;
    }

    const uint32_t dailyConsumptionMl = static_cast<uint32_t>(_pumpingRateMlPerMin) * _pumpingDurationSec / SECOND_PER_MINUTE / _pumpingIntervalDays;

    return castToUInt16(dailyConsumptionMl);
  }

  bool isEnabled() const {
    return _enabled;
  }

  void setEnabled(bool enabled) {
    _enabled = enabled;

    if (!_enabled) {
      stopPumping();
    }
  }

  uint8_t getPumpingIntervalDays() const {
    return _pumpingIntervalDays;
  }

  void setPumpingIntervalDays(uint8_t days) {
    _pumpingIntervalDays = days;
  }

  uint8_t getPumpingDurationSec() const {
    return _pumpingDurationSec;
  }

  void setPumpingDurationSec(uint8_t sec) {
    _pumpingDurationSec = sec;
  }

  uint16_t getPumpingRateMlPerMin() const {
    return _pumpingRateMlPerMin;
  }

  void setPumpingRateMlPerMin(uint16_t mlPerMin) {
    _pumpingRateMlPerMin = mlPerMin;
  }

private:
  static constexpr uint32_t MS_PER_SECOND = 1000UL;
  static constexpr uint32_t SECOND_PER_MINUTE = 60UL;
  static constexpr uint32_t MS_PER_DAY = 24UL * 60UL * SECOND_PER_MINUTE * MS_PER_SECOND;

  const uint8_t _pin;

  bool _enabled;
  uint8_t _pumpingIntervalDays;
  uint8_t _pumpingDurationSec;
  uint16_t _pumpingRateMlPerMin;

  bool _isPumping = false;
  uint32_t _pumpingStateChangedAt = 0;

  void setPumpingState(bool isPumping) {
    _isPumping = isPumping;
    _pumpingStateChangedAt = millis();

    digitalWrite(_pin, isPumping ? HIGH : LOW);
  }
};