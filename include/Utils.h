#pragma once

#include <Arduino.h>
#include <avr/wdt.h>

template <typename T>
inline T castTo(uint32_t value, T maxValue) {
  return value > maxValue ? maxValue : static_cast<T>(value);
}

inline uint16_t castToUInt16(uint32_t value, uint16_t maxValue = UINT16_MAX) {
  return castTo<uint16_t>(value, maxValue);
}

template <typename T>
inline T stepValue(T value, T minValue, T maxValue, int16_t step) {
  const int32_t newValue = static_cast<int32_t>(value) + step;

  if (newValue < minValue) {
    return minValue;
  }

  if (newValue > maxValue) {
    return maxValue;
  }

  return static_cast<T>(newValue);
}

[[noreturn]] inline void reboot() {
  wdt_enable(WDTO_15MS);
  while (true) {
  }
}