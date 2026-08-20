#pragma once

#include <Arduino.h>
#include <EEPROM.h>
#include "domain/Settings.h"

class SettingsStorage final {
public:
  static Settings load() {
    Settings settings;

    if (EEPROM.read(SETTINGS_VERSION_ADDRESS) == SETTINGS_VERSION) {
      EEPROM.get(SETTINGS_ADDRESS, settings);
    }

    return settings;
  }

  static void save(const Settings& settings) {
    EEPROM.put(SETTINGS_ADDRESS, settings);
    EEPROM.update(SETTINGS_VERSION_ADDRESS, SETTINGS_VERSION);
  }

  static void reset() {
    Settings defaultSettings;
    save(defaultSettings);
  }

private:
  static constexpr uint16_t SETTINGS_VERSION_ADDRESS = 10;
  static constexpr uint16_t SETTINGS_ADDRESS = SETTINGS_VERSION_ADDRESS + sizeof(SETTINGS_VERSION);
};