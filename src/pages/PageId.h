#pragma once

#include <Arduino.h>

enum PageId : uint8_t {
  MAIN_PAGE_ID,
  MENU_PAGE_ID,
  PUMP_SETTINGS_PAGE_ID,
  TANK_SETTINGS_PAGE_ID,
  INFO_PAGE_ID,
  FACTORY_RESET_PAGE_ID,
};