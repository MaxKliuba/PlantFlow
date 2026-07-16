/*
   LiquidCrystalUI - Library
   https://github.com/MaxKliuba/LiquidCrystalUI
   by MaxClub Technology, 2022
*/

#pragma once

#include <inttypes.h>

class ILcdNavigation {
  public:
    virtual ~ILcdNavigation() = default;
    
    virtual void navigateTo(uint8_t pageId, bool saveState = true) = 0;
};