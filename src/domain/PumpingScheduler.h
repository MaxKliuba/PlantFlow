#pragma once

#include <Arduino.h>
#include "Utils.h"
#include "Pump.h"

class PumpingScheduler final {
public:
  PumpingScheduler(Pump& pump, const uint32_t (*getTimestampSec)(), void (*onSaveTimestampSec)(uint32_t))
      : _pump(pump), _getTimestampSec(getTimestampSec), _onSaveTimestampSec(onSaveTimestampSec) {}

  void tick() {
    if (!_enabled) {
      return;
    }

    if (isPumping()) {
      if (isComplete()) {
        stopPumping();
      }
    } else if (isReady()) {
      startPumping();
    }
  }

  bool isPumping() const {
    return _pump.isOn();
  }

  void startPumping() {
    if (isPumping()) {
      return;
    }

    _pump.turnOn();

    if (_getTimestampSec) {
      _lastPumpingTimestampSec = _getTimestampSec();
      if (_onSaveTimestampSec) {
        _onSaveTimestampSec(_lastPumpingTimestampSec);
      }
    }
  }

  void stopPumping() {
    if (!isPumping()) {
      return;
    }

    _pump.turnOff();
  }

  uint32_t calculateSecondsUntilNextPumping() const {
    if (!_enabled || !_getTimestampSec) {
      return 0;
    }

    const uint32_t elapsed = _getTimestampSec() - _lastPumpingTimestampSec;
    const uint32_t interval = _intervalDays * _SECONDS_PER_DAY;

    return interval > elapsed ? interval - elapsed : 0;
  }

  uint16_t calculateDailyConsumptionMl() const {
    if (!_enabled || _intervalDays == 0) {
      return 0;
    }

    const uint32_t dailyConsumptionMl = static_cast<uint32_t>(_pump.getRateMlPerMin()) *
                                        _durationSec / _SECONDS_PER_MINUTE / _intervalDays;

    return castToUInt16(dailyConsumptionMl);
  }

  bool isEnabled() const {
    return _enabled;
  }

  void setEnabled(bool enabled) {
    _enabled = enabled;

    if (!enabled && isPumping()) {
      stopPumping();
    }
  }

  uint8_t getIntervalDays() const {
    return _intervalDays;
  }

  void setIntervalDays(uint8_t days) {
    _intervalDays = days;
  }

  uint8_t getDurationSec() const {
    return _durationSec;
  }

  void setDurationSec(uint8_t sec) {
    _durationSec = sec;
  }

  uint32_t getLastPumpingTimestampSec() const {
    return _lastPumpingTimestampSec;
  }

  void setLastPumpingTimestampSec(uint32_t sec) {
    _lastPumpingTimestampSec = sec;
  }

private:
  static constexpr uint32_t _SECONDS_PER_MINUTE = 60UL;
  static constexpr uint32_t _SECONDS_PER_DAY = 24UL * 60UL * _SECONDS_PER_MINUTE;

  Pump& _pump;
  const uint32_t (*_getTimestampSec)();
  void (*_onSaveTimestampSec)(uint32_t);

  bool _enabled = false;
  uint8_t _intervalDays = 0;
  uint8_t _durationSec = 0;
  uint32_t _lastPumpingTimestampSec = 0;

  bool isReady() const {
    if (!_getTimestampSec || _intervalDays == 0) {
      return false;
    }

    return _getTimestampSec() - _lastPumpingTimestampSec >= static_cast<uint32_t>(_intervalDays) * _SECONDS_PER_DAY;
  }

  bool isComplete() const {
    if (!_getTimestampSec || _durationSec == 0) {
      return false;
    }

    return _getTimestampSec() - _lastPumpingTimestampSec >= _durationSec;
  }
};