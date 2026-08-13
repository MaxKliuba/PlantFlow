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
#define ENC_BTN_HOLD_TIMEOUT_MS 500

EncButton2<EB_ENCBTN> enc(INPUT, ENC_A_PIN, ENC_B_PIN, ENC_BTN_PIN);
volatile bool encActionRequested = false;

Settings settings;

#define PUMP_1_PIN 13
#define PUMP_2_PIN 12

Pump pumps[PUMP_COUNT] = {
  Pump(PUMP_1_PIN),
  Pump(PUMP_2_PIN),
};

Tank tank;

#define AUTORETURN_TIMEOUT_MS 10000
#define SLEEP_TIMEOUT_MS 20000

uint32_t autoreturnTimer = 0;
uint32_t sleepTimer = 0;
bool isSleep = false;
bool wakeUpRequested = false;

void onInterrupt() {
  encActionRequested = true;
  enc.tickISR();
}

void tickPumpsIfPumpPage();
bool isPumping();

void handleEncAction();
void handleAutoreturn();
void handleSleep();
void handleWakeUp();

void setup() {
  lcd.init();
  lcd.setBacklight(true);

  PumpPage::initViews();
  MenuPage::initViews();
  PumpSettingsPage::initViews();
  TankSettingsPage::initViews();
  InfoPage::initViews();
  FactoryResetPage::initViews();

  enc.setHoldTimeout(ENC_BTN_HOLD_TIMEOUT_MS);
  attachInterrupt(digitalPinToInterrupt(ENC_A_PIN), onInterrupt, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENC_BTN_PIN), onInterrupt, CHANGE);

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
  enc.tick();
  pager.tick();
  tickPumpsIfPumpPage();

  handleEncAction();
  handleAutoreturn();
  handleSleep();
  handleWakeUp();
}

void tickPumpsIfPumpPage() {
  if (pager.getCurrentPageId() != PUMP_PAGE_ID) {
    return;
  }

  for (Pump& pump : pumps) {
    pump.tick();
  }
}

bool isPumping() {
  for (Pump& pump : pumps) {
    if (pump.isPumping()) {
      return true;
    }
  }

  return false;
}

void handleEncAction() {
  if (!encActionRequested) {
    return;
  }

  const uint32_t now = millis();

  autoreturnTimer = now;
  sleepTimer = now;
  wakeUpRequested = isSleep;

  encActionRequested = false;
}

void handleAutoreturn() {
  const uint32_t now = millis();

  if (pager.getCurrentPageId() == PUMP_PAGE_ID || PumpSettingsPage::state.isCalibrating) {
    autoreturnTimer = now;

    return;
  }

  if (now - autoreturnTimer >= AUTORETURN_TIMEOUT_MS) {
    pager.navigateBackTo(PUMP_PAGE_ID);
    autoreturnTimer = now;
  }
}

void handleSleep() {
  if (isSleep) {
    return;
  }

  const uint32_t now = millis();

  if (PumpPage::state.isPumpingWhileHeld || PumpSettingsPage::state.isCalibrating || isPumping()) {
    sleepTimer = now;

    return;
  }

  if (now - sleepTimer >= SLEEP_TIMEOUT_MS) {
    lcd.setBacklight(false);
    sleepTimer = now;
    isSleep = true;
  }
}

void handleWakeUp() {
  if (!wakeUpRequested) {
    return;
  }

  lcd.setBacklight(true);
  wakeUpRequested = false;
  isSleep = false;
}