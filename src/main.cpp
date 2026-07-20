#include <Arduino.h>

#include <LiquidCrystal_I2C.h>
#include <LcdUI.h>

#include <EncButton2.h>
// #include <EEPROM.h>

#include "Pump.h"
#include "Tank.h"

#define PUMP_COUNT 2

#include "pages/MainPage.h"
#include "pages/MenuPage.h"
#include "pages/PumpSettingsPage.h"
#include "pages/TankSettingsPage.h"
#include "pages/InfoPage.h"
#include "pages/FactoryResetPage.h"

#define LCD_ADDRESS 0x3f // 0x3f or 0x27
#define LCD_COLS 16
#define LCD_ROWS 2
#define BACK_STACK_SIZE 2

LiquidCrystal_I2C _lcd(LCD_ADDRESS, LCD_COLS, LCD_ROWS);
LcdI2C lcd(_lcd, LCD_COLS, LCD_ROWS);

LcdPage* pages[] = {
  &MainPage::page,
  &MenuPage::page,
  &PumpSettingsPage::page,
  &TankSettingsPage::page,
  &InfoPage::page,
  &FactoryResetPage::page,
};
LcdPager<BACK_STACK_SIZE> pager(pages);

#define ENC_A_PIN 3
#define ENC_B_PIN 4
#define ENC_BTN_PIN 5

EncButton2<EB_ENCBTN> enc(INPUT, ENC_A_PIN, ENC_B_PIN, ENC_BTN_PIN);

#define PUMP_1_PIN 13
#define PUMP_2_PIN 12

constexpr bool DEFAULT_PUMP_ENABLED = true;
constexpr uint8_t DEFAULT_PUMPING_INTERVAL_DAYS = 3;
constexpr uint8_t DEFAULT_PUMPING_DURATION_SEC = 10;
constexpr uint16_t DEFAULT_PUMPING_RATE_ML_PER_MIN = 2000;
constexpr uint8_t DEFAULT_TANK_CAPACITY_L = 5;

Pump pumps[PUMP_COUNT] = {
  Pump(
    PUMP_1_PIN,
    DEFAULT_PUMPING_INTERVAL_DAYS,
    DEFAULT_PUMPING_DURATION_SEC,
    DEFAULT_PUMPING_RATE_ML_PER_MIN,
    DEFAULT_PUMP_ENABLED),
  Pump(
    PUMP_2_PIN,
    DEFAULT_PUMPING_INTERVAL_DAYS,
    DEFAULT_PUMPING_DURATION_SEC,
    DEFAULT_PUMPING_RATE_ML_PER_MIN,
    DEFAULT_PUMP_ENABLED),
};

Tank tank(DEFAULT_TANK_CAPACITY_L);

void setup() {
  pinMode(2, OUTPUT); // TODO : Stub for testing, remove later
  digitalWrite(2, LOW);
  pinMode(6, OUTPUT);
  digitalWrite(6, HIGH);

  lcd.init();
  lcd.setBacklight(true);

  MainPage::initViews();
  MenuPage::initViews();
  PumpSettingsPage::initViews();
  TankSettingsPage::initViews();
  InfoPage::initViews();
  FactoryResetPage::initViews();

  for (Pump& pump : pumps) { // TODO: Load pump configuration from EEPROM
    pump.setEnabled(DEFAULT_PUMP_ENABLED);
    pump.setPumpingIntervalDays(DEFAULT_PUMPING_INTERVAL_DAYS);
    pump.setPumpingDurationSec(DEFAULT_PUMPING_DURATION_SEC);
    pump.setPumpingRateMlPerMin(DEFAULT_PUMPING_RATE_ML_PER_MIN);
  }

  tank.setCapacityL(DEFAULT_TANK_CAPACITY_L); // TODO: Load tank configuration from EEPROM
}

void loop() {
  enc.tick();
  pager.tick();

  for (Pump& pump : pumps) {
    pump.tick();
  }
}