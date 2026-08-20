#pragma once

#include <Arduino.h>
#include "Utils.h"

class Tank final {
public:
  uint8_t getCapacityL() const {
    return _capacityL;
  }

  void setCapacityL(uint8_t liters) {
    _capacityL = liters;
  }

  static uint16_t calculateCapacityDays(uint8_t capacityL, uint16_t dailyConsumptionMl) {
    if (dailyConsumptionMl == 0) {
      return 0;
    }

    const uint32_t capacityDays = (capacityL * 1000UL) / dailyConsumptionMl;

    return castToUInt16(capacityDays);
  }

private:
  uint8_t _capacityL = 0;
};