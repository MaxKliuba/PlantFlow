#include <Arduino.h>

#include <LiquidCrystal_I2C.h>
#include <LcdUI.h>
#include <LcdI2C.h>

#include <RTClib.h>
#include <EncButton2.h>

#define CHANNEL_COUNT 2

#include "data/SettingsStorage.h"
#include "domain/Settings.h"
#include "domain/Pump.h"
#include "domain/PumpingScheduler.h"
#include "domain/Tank.h"
#include "ui/PageId.h"
#include "ui/MainPage.h"
#include "ui/ClockPage.h"
#include "ui/MenuPage.h"
#include "ui/PumpingSettingsPage.h"
#include "ui/TankSettingsPage.h"
#include "ui/DateTimeSettingsPage.h"
#include "ui/FactoryResetPage.h"

#define LCD_ADDRESS 0x3f // 0x3f or 0x27
#define LCD_COLS 16
#define LCD_ROWS 2
#define BACK_STACK_SIZE 2

LiquidCrystal_I2C _lcd(LCD_ADDRESS, LCD_COLS, LCD_ROWS);
LcdI2C lcd(_lcd, LCD_COLS, LCD_ROWS);

LcdPage* pages[] = {
  &MainPage::page,
  &ClockPage::page,
  &MenuPage::page,
  &PumpingSettingsPage::page,
  &TankSettingsPage::page,
  &DateTimeSettingsPage::page,
  &FactoryResetPage::page,
};
LcdPager<BACK_STACK_SIZE> pager(pages);

RTC_Millis rtc; // TODO: RTC_DS3231 rtc;

#define ENC_A_PIN 3
#define ENC_B_PIN 4
#define ENC_BTN_PIN 2
#define ENC_BTN_HOLD_TIMEOUT_MS 500

EncButton2<EB_ENCBTN> enc(INPUT, ENC_A_PIN, ENC_B_PIN, ENC_BTN_PIN);
volatile bool encActionRequested = false;

Settings settings;

#define PUMP_1_PIN 13
#define PUMP_2_PIN 12

Pump pumps[CHANNEL_COUNT] = {
  Pump(PUMP_1_PIN),
  Pump(PUMP_2_PIN),
};

const uint32_t getTimestampSec() {
  return rtc.now().unixtime();
}

void saveLastPumpingTimestampSec(uint32_t sec, uint8_t index) {
  settings.pumpingSettings[index].lastPumpingTimestampSec = sec;
  SettingsStorage::save(settings);
}

void onSaveTimestamp0(uint32_t timestamp) {
  saveLastPumpingTimestampSec(timestamp, 0);
}

void onSaveTimestamp1(uint32_t timestamp) {
  saveLastPumpingTimestampSec(timestamp, 1);
}

PumpingScheduler pumpingSchedulers[CHANNEL_COUNT] = {
  PumpingScheduler(pumps[0], getTimestampSec, onSaveTimestamp0),
  PumpingScheduler(pumps[1], getTimestampSec, onSaveTimestamp1),
};

Tank tank;

#define SCREENSAVER_TIMEOUT_MS 20000

uint32_t lastActivityAt = 0;
bool isScreensaverActive = false;
bool screensaverExitRequested = false;

void onInterrupt() {
  encActionRequested = true;
  enc.tickISR();
}

void tickPumpingSchedulers();
bool isPumping();
void handleEncAction();
void handleScreensaver();
void handleScreensaverExit();

void setup() {
  lcd.init();
  lcd.setBacklight(true);

  MainPage::initViews();
  MenuPage::initViews();
  PumpingSettingsPage::initViews();
  TankSettingsPage::initViews();
  DateTimeSettingsPage::initViews();
  FactoryResetPage::initViews();

  rtc.begin(DateTime(F(__DATE__), F(__TIME__))); // TODO: rtc.begin();
  // if (rtc.lostPower()) {
  //   rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  // }

  enc.setHoldTimeout(ENC_BTN_HOLD_TIMEOUT_MS);
  attachInterrupt(digitalPinToInterrupt(ENC_A_PIN), onInterrupt, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENC_BTN_PIN), onInterrupt, CHANGE);

  settings = SettingsStorage::load();
  for (uint8_t i = 0; i < CHANNEL_COUNT; i++) {
    const PumpingSettings& pumpingSettings = settings.pumpingSettings[i];

    Pump& pump = pumps[i];
    pump.setRateMlPerMin(pumpingSettings.rateMlPerMin);

    PumpingScheduler& scheduler = pumpingSchedulers[i];
    scheduler.setEnabled(pumpingSettings.enabled);
    scheduler.setIntervalDays(pumpingSettings.intervalDays);
    scheduler.setDurationSec(pumpingSettings.durationSec);
    scheduler.setLastPumpingTimestampSec(pumpingSettings.lastPumpingTimestampSec);
  }
  tank.setCapacityL(settings.tankSettings.capacityL);
}

void loop() {
  enc.tick();
  pager.tick();
  tickPumpingSchedulers();

  handleEncAction();
  handleScreensaver();
  handleScreensaverExit();
}

void tickPumpingSchedulers() {
  if (PumpingSettingsPage::state.isDurationCalibrating) {
    return;
  }

  for (PumpingScheduler& scheduler : pumpingSchedulers) {
    scheduler.tick();
  }
}

bool isPumping() {
  for (PumpingScheduler& scheduler : pumpingSchedulers) {
    if (scheduler.isPumping()) {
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

  lastActivityAt = now;
  screensaverExitRequested = isScreensaverActive;

  encActionRequested = false;
}

void handleScreensaver() {
  if (isScreensaverActive) {
    return;
  }

  const uint32_t now = millis();

  if (MainPage::state.isPumpingWhileHeld || PumpingSettingsPage::state.isDurationCalibrating || isPumping()) {
    lastActivityAt = now;

    return;
  }

  if (now - lastActivityAt >= SCREENSAVER_TIMEOUT_MS) {
    pager.navigateTo(CLOCK_PAGE_ID);
    lcd.setBacklight(false);
    lastActivityAt = now;
    isScreensaverActive = true;
  }
}

void handleScreensaverExit() {
  if (!screensaverExitRequested) {
    return;
  }

  pager.navigateBack();
  lcd.setBacklight(true);
  screensaverExitRequested = false;
  isScreensaverActive = false;
}