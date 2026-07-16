#pragma once

#include <Arduino.h>

inline uint16_t cast(uint32_t value) {
  return value > UINT16_MAX ? UINT16_MAX : static_cast<uint16_t>(value);
}