#pragma once

#include <Arduino.h>
#include <LcdUI.h>

namespace BigFont {
constexpr uint8_t WIDTH = 3;
constexpr uint8_t HEIGHT = 2;

enum Char : uint8_t {
  _0,
  _1,
  _2,
  _3,
  _4,
  _5,
  _6,
  _7,
  _8,
  _9,
  __, // BLANK
  _X, // FILLED
};

constexpr uint8_t _SYMBOLS[][WIDTH * HEIGHT] = {
  {1, 7, 0, 1, 5, 0}, // 0
  {_BLANK_CHAR, _BLANK_CHAR, 0, _BLANK_CHAR, _BLANK_CHAR, 0}, // 1
  {4, 2, 0, 1, 5, 5}, // 2
  {4, 2, 0, 6, 5, 0}, // 3
  {1, 5, 0, _BLANK_CHAR, _BLANK_CHAR, 0}, // 4
  {1, 2, 3, 6, 5, 0}, // 5
  {1, 2, 3, 1, 5, 0}, // 6
  {1, 7, 0, _BLANK_CHAR, _BLANK_CHAR, 0}, // 7
  {1, 2, 0, 1, 5, 0}, // 8
  {1, 2, 0, 6, 5, 0}, // 9
  {_BLANK_CHAR, _BLANK_CHAR, _BLANK_CHAR, _BLANK_CHAR, _BLANK_CHAR, _BLANK_CHAR}, // BLANK
  {_FILLED_CHAR, _FILLED_CHAR, _FILLED_CHAR, _FILLED_CHAR, _FILLED_CHAR, _FILLED_CHAR}, // FILLED
};

constexpr uint8_t _CHARMAPS[][8] = {
  // 0
  {
    0b11100,
    0b11110,
    0b11110,
    0b11110,
    0b11110,
    0b11110,
    0b11110,
    0b11100,
  },
  // 1
  {
    0b00111,
    0b01111,
    0b01111,
    0b01111,
    0b01111,
    0b01111,
    0b01111,
    0b00111,
  },
  // 2
  {
    0b11111,
    0b11111,
    0b00000,
    0b00000,
    0b00000,
    0b00000,
    0b11111,
    0b11111,
  },
  // 3
  {
    0b11110,
    0b11100,
    0b00000,
    0b00000,
    0b00000,
    0b00000,
    0b11000,
    0b11100,
  },
  // 4
  {
    0b01111,
    0b00111,
    0b00000,
    0b00000,
    0b00000,
    0b00000,
    0b00011,
    0b00111,
  },
  // 5
  {
    0b00000,
    0b00000,
    0b00000,
    0b00000,
    0b00000,
    0b00000,
    0b11111,
    0b11111,
  },
  // 6
  {
    0b00000,
    0b00000,
    0b00000,
    0b00000,
    0b00000,
    0b00000,
    0b00111,
    0b01111,
  },
  // 7
  {
    0b11111,
    0b11111,
    0b00000,
    0b00000,
    0b00000,
    0b00000,
    0b00000,
    0b00000,
  },
};

void print(ILcd& lcd, Char c, uint8_t x, uint8_t y) {
  for (uint8_t i = 0; i < HEIGHT; i++) {
    for (uint8_t j = 0; j < WIDTH; j++) {
      uint8_t location = _SYMBOLS[c][WIDTH * i + j];
      switch (location) {
        case _BLANK_CHAR:
          lcd.setCursor(x + j, y + i);
          lcd.write(_BLANK_CHAR);
          break;
        case _FILLED_CHAR:
          lcd.setCursor(x + j, y + i);
          lcd.write(_FILLED_CHAR);
          break;
        default:
          lcd.createChar(location, _CHARMAPS[location]);
          lcd.setCursor(x + j, y + i);
          lcd.write(location);
          break;
      }
    }
  }
}
} // namespace BigFont