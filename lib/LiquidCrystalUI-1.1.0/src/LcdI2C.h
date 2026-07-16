/*
   LiquidCrystalUI - Library
   https://github.com/MaxKliuba/LiquidCrystalUI
   by MaxClub Technology, 2022
*/

#pragma once

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "ILcd.h"

class LcdI2C : public ILcd {
  public:
    LcdI2C(LiquidCrystal_I2C& lcd, uint8_t cols, uint8_t rows)
      : _lcd(lcd), _cols(cols), _rows(rows) {}

    void init() override {
        _lcd.init();
    }

    void setBacklight(bool isEnabled) override {
        isEnabled ? _lcd.backlight() : _lcd.noBacklight();
    }

    uint8_t getCols() const override {
      return _cols;
    }

    uint8_t getRows() const override {
      return _rows;
    }

    void clear() override {
      _lcd.clear();
    }

    void createChar(uint8_t location, const uint8_t* charmap) override {
      _lcd.createChar(location, const_cast<uint8_t*>(charmap));
    }

    void setCursor(uint8_t col, uint8_t row) override {
      _lcd.setCursor(col, row);
    }

    void setCursorVisibility(bool isVisible) override {
      isVisible ? _lcd.cursor() : _lcd.noCursor();
    }

    void setCursorBlinking(bool isBlinking) override {
      isBlinking ? _lcd.blink() : _lcd.noBlink();
    }

    void write(uint8_t value) override {
      _lcd.write(value);
    }

    void print(const char* str) override {
      _lcd.print(str);
    }

    void print(const __FlashStringHelper* str) override {
      _lcd.print(str);
    }

  private:
    LiquidCrystal_I2C& _lcd;
    uint8_t _cols;
    uint8_t _rows;
};