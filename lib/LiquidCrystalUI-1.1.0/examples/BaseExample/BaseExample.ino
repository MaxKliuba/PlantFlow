/*
   LcdUI - Library
   https://github.com/MaxKliuba/LcdUI
   by MaxClub Technology, 2022
*/

#include <LiquidCrystal_I2C.h> // https://docs.arduino.cc/libraries/liquidcrystal-i2c/#Releases
#include <LcdI2C.h>
#include <LcdUtils.h>
#include <LcdView.h>
#include <LcdPage.h>
#include <LcdPager.h>

#include <EncButton.h> // https://github.com/GyverLibs/EncButton/releases/tag/2.0

#define LCD_ADDRESS 0x3f // 0x3f or 0x27
#define LCD_COLS 16
#define LCD_ROWS 2

LiquidCrystal_I2C _lcd(LCD_ADDRESS, LCD_COLS, LCD_ROWS);
LcdI2C lcd(_lcd, LCD_COLS, LCD_ROWS);

#define ENC_A_PIN 3
#define ENC_B_PIN 4
#define ENC_BTN_PIN 5

EncButton<EB_TICK, ENC_A_PIN, ENC_B_PIN, ENC_BTN_PIN> enc(INPUT);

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
LcdPager pager(pages);

void setup() {
  lcd.init();
  lcd.setBacklight(true);

  MenuPage::initViews();
  // ...Page::initViews();
}

void loop() {
  enc.tick();
  pager.tick();
}
