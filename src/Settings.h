#pragma once

#include <Arduino.h>

constexpr uint8_t SETTINGS_VERSION = 1; // Increase if the structure changes

struct TankSettings {
  uint8_t capacityL = 5;
};

struct PumpSettings {
  bool enabled = false;
  uint8_t pumpingIntervalDays = 3;
  uint8_t pumpingDurationSec = 10;
  uint16_t pumpingRateMlPerMin = 2000;
};

struct Settings {
  TankSettings tankSettings;
  PumpSettings pumpSettings[PUMP_COUNT];
};