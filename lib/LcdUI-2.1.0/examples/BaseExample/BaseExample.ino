#include <LiquidCrystal_I2C.h> // https://docs.arduino.cc/libraries/liquidcrystal-i2c/#Releases
#include <LcdUI.h>
#include <LcdI2C.h>

#define LCD_ADDRESS 0x3f // 0x3f or 0x27
#define LCD_COLS 16
#define LCD_ROWS 2

LiquidCrystal_I2C _lcd(LCD_ADDRESS, LCD_COLS, LCD_ROWS);
LcdI2C lcd(_lcd, LCD_COLS, LCD_ROWS);

enum Action : uint8_t {
  IDLE,
  UP,
  DOWN,
  CLICK
};
Action action = IDLE;

#define MENU_PAGE_ID 0
// ..._PAGE_ID 1
// ...

#include "MenuPage.h"
// #include "...Page.h"
// ...

LcdPage* pages[] = {
  &MenuPage::page,
  // &...Page::page,
  // ...
};
LcdPager<> pager(pages);

void setup() {
  lcd.init();
  lcd.setBacklight(true);

  MenuPage::initViews();
  // ...Page::initViews();

  Serial.begin(9600);
  Serial.println(F("Input 'W' for UP, 'S' for DOWN, 'C' for CLICK."));
}

void loop() {
  readAction(); // Read user input. For example, buttons, rotary encoder, etc. In this example, we read from Serial input.

  pager.tick();

  action = IDLE;
}

void readAction() {
  if (Serial.available()) {
    switch (Serial.read()) {
      case 'W': action = UP; break;
      case 'S': action = DOWN; break;
      case 'C': action = CLICK; break;
      default: action = IDLE;
    }
  }
}