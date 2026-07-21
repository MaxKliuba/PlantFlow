#include <Arduino.h>

#include <LiquidCrystal_I2C.h>
#include <LcdUI.h>

#include <EncButton2.h>

#define PUMP_COUNT 2

#include "Settings.h"
#include "SettingsStorage.h"
#include "Pump.h"
#include "Tank.h"

#include "pages/PageId.h"
#include "pages/PumpPage.h"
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
  &PumpPage::page,
  &MenuPage::page,
  &PumpSettingsPage::page,
  &TankSettingsPage::page,
  &InfoPage::page,
  &FactoryResetPage::page,
};
LcdPager<BACK_STACK_SIZE> pager(pages);

#define ENC_A_PIN 3
#define ENC_B_PIN 4
#define ENC_BTN_PIN 2

EncButton2<EB_ENCBTN> enc(INPUT, ENC_A_PIN, ENC_B_PIN, ENC_BTN_PIN);

Settings settings;

#define PUMP_1_PIN 13
#define PUMP_2_PIN 12

Pump pumps[PUMP_COUNT] = {
  Pump(PUMP_1_PIN),
  Pump(PUMP_2_PIN),
};

Tank tank;

#define AUTORETURN_TIMEOUT_MS 10000
#define SLEEP_TIMEOUT_MS 30000

uint32_t autoreturnTimer = 0;
uint32_t sleepTimer = 0;
bool isSleep = false;

volatile bool hasAction = false;

void onEncAInterrupt() {
  hasAction = true;
  enc.tick();
}

void onEncBtnInterrupt() {
  hasAction = true;
  enc.tick();
}

void tickPumpsIfPumpPage();
void handleAutoreturn(uint32_t);
void handleSleep(uint32_t);
void handleAction(uint32_t);

void setup() {
  pinMode(5, OUTPUT); // TODO: Stub for testing, remove later
  digitalWrite(5, LOW);
  pinMode(6, OUTPUT);
  digitalWrite(6, HIGH);

  lcd.init();
  lcd.setBacklight(true);

  PumpPage::initViews();
  MenuPage::initViews();
  PumpSettingsPage::initViews();
  TankSettingsPage::initViews();
  InfoPage::initViews();
  FactoryResetPage::initViews();

  attachInterrupt(digitalPinToInterrupt(ENC_A_PIN), onEncAInterrupt, FALLING);
  attachInterrupt(digitalPinToInterrupt(ENC_BTN_PIN), onEncBtnInterrupt, FALLING);

  settings = SettingsStorage::load();

  for (uint8_t i = 0; i < PUMP_COUNT; i++) {
    Pump& pump = pumps[i];
    const PumpSettings& pumpSettings = settings.pumpSettings[i];

    pump.setEnabled(pumpSettings.enabled);
    pump.setPumpingIntervalDays(pumpSettings.pumpingIntervalDays);
    pump.setPumpingDurationSec(pumpSettings.pumpingDurationSec);
    pump.setPumpingRateMlPerMin(pumpSettings.pumpingRateMlPerMin);
  }
  tank.setCapacityL(settings.tankSettings.capacityL);
}

void loop() {
  const uint32_t now = millis();

  enc.tick();
  pager.tick();
  tickPumpsIfPumpPage();

  handleAction(now);
  handleAutoreturn(now);
  handleSleep(now);
}

void tickPumpsIfPumpPage() {
  if (pager.getCurrentPageId() != PUMP_PAGE_ID) {
    return;
  }

  for (Pump& pump : pumps) {
    pump.tick();
  }
}

void handleAutoreturn(uint32_t now) {
  if (pager.getCurrentPageId() == PUMP_PAGE_ID) {
    autoreturnTimer = now;

    return;
  }

  if (now - autoreturnTimer >= AUTORETURN_TIMEOUT_MS) {
    pager.navigateTo(PUMP_PAGE_ID, LCD_NO_ARG, false);
  }
}

void handleSleep(uint32_t now) {
  if (isSleep) {
    return;
  }

  if (now - sleepTimer >= SLEEP_TIMEOUT_MS) {
    lcd.setBacklight(false);
    isSleep = true;
  }
}

void handleAction(uint32_t now) {
  if (!hasAction) {
    return;
  }

  autoreturnTimer = now;
  sleepTimer = now;
  hasAction = false;

  if (isSleep) {
    lcd.setBacklight(true);
    isSleep = false;
  }
}