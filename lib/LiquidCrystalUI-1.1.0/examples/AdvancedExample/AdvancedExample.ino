/*
   LiquidCrystalUI - Library
   https://github.com/MaxKliuba/LiquidCrystalUI
   by MaxClub Technology, 2022
*/

#define VERSION F("v1.1.0")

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

#define MAIN_PAGE_ID 0
#define DATETIME_PAGE_ID 1
#define DETAILS_PAGE_ID 2
#define MENU_PAGE_ID 3
#define SET_VALUES_PAGE_ID 4
#define PROGRESSBAR_PAGE_ID 5
#define GRAPH_PAGE_ID 6
#define CUSTOM_VIEW_PAGE_ID 7
#define RESET_VALUES_PAGE_ID 8

struct Values {
  byte textValue = 0;
  byte charValue = 48;
  bool switchValue = false;
  bool checkBoxValue = false;
  byte progressBarValue = 0;
  uint8_t graphValues[16] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
};

struct {
  bool editTitleOnPageInit = false;
  Values values;
} state;

#include "MainPage.h"
#include "DateTimePage.h"
#include "DetailsPage.h"
#include "MenuPage.h"
#include "SetValuesPage.h"
#include "ProgressBarPage.h"
#include "GraphPage.h"
#include "CustomViewPage.h"
#include "ResetValuesPage.h"

LcdPage* pages[] = {
  &MainPage::page,
  &DateTimePage::page,
  &DetailsPage::page,
  &MenuPage::page,
  &SetValuesPage::page,
  &ProgressBarPage::page,
  &GraphPage::page,
  &CustomViewPage::page,
  &ResetValuesPage::page,
};
LcdPager pager(pages);

void setup() {
  lcd.init();
  lcd.setBacklight(true);

  MainPage::initViews();
  DateTimePage::initViews();
  DetailsPage::initViews();
  MenuPage::initViews();
  SetValuesPage::initViews();
  ProgressBarPage::initViews();
  GraphPage::initViews();
  ResetValuesPage::initViews();

  pinMode(2, OUTPUT);
  digitalWrite(2, LOW);

  pinMode(6, OUTPUT);
  digitalWrite(6, HIGH);
}

void loop() {
  enc.tick();
  pager.tick();
}
