#pragma once

#include <Arduino.h>
#include <avr/wdt.h>

inline uint16_t cast(uint32_t value) {
  return value > UINT16_MAX ? UINT16_MAX : static_cast<uint16_t>(value);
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