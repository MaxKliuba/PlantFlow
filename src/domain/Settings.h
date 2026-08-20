#pragma once

#include <Arduino.h>

constexpr uint8_t SETTINGS_VERSION = 1; // Increment when the structure changes

struct TankSettings {
  uint8_t capacityL = 5;
};

struct PumpingSettings {
  bool enabled = false;
  uint8_t intervalDays = 3;
  uint8_t durationSec = 10;
  uint16_t rateMlPerMin = 2000;
  uint32_t lastPumpingTimestampSec = 0;
};

struct Settings {
  TankSettings tankSettings;
  PumpingSettings pumpingSettings[CHANNEL_COUNT];
};