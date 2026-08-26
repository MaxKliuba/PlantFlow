#pragma once

#include <Arduino.h>
#include <LcdUI.h>
#include <LcdI2C.h>
#include <EncButton2.h>
#include "PageId.h"
#include "StringRes.h"
#include "Utils.h"
#include "data/SettingsStorage.h"
#include "domain/Settings.h"
#include "domain/PumpingScheduler.h"
#include "domain/Tank.h"

extern LcdI2C lcd;
extern EncButton2<EB_ENCBTN> enc;
extern Settings settings;
extern PumpingScheduler pumpingSchedulers[];
extern Tank tank;

namespace TankSettingsPage {
enum ViewId : uint8_t {
  BACK_CHARMAP_VIEW_ID,
  TITLE_VIEW_ID,
  CAPACITY_LABEL_VIEW_ID,
  CAPACITY_VALUE_VIEW_ID,
  CAPACITY_UNIT_VIEW_ID,
  CAPACITY_DAYS_LABEL_VIEW_ID,
  CAPACITY_DAYS_VALUE_VIEW_ID,
  CAPACITY_DAYS_UNIT_VIEW_ID,
};

constexpr uint8_t MIN_CAPACITY_L = 1;
constexpr uint8_t MAX_CAPACITY_L = 99;
constexpr uint8_t DEFAULT_STEP_L = 1;
constexpr uint8_t FAST_STEP_L = 5;
constexpr uint16_t MAX_CAPACITY_DAYS = 999;

struct {
  uint8_t capacityL;
  uint16_t capacityDays;
  uint16_t dailyConsumptionMl;
} state;

const char* getCapacity() {
  static char buffer[3];
  snprintf(buffer, sizeof(buffer), "%2u", state.capacityL);
  return buffer;
}

const char* getCapacityDays() {
  static char buffer[4];
  snprintf(buffer, sizeof(buffer), "%3u", min(state.capacityDays, MAX_CAPACITY_DAYS));
  return buffer;
}

LcdBackCharmapView backCharmapView(lcd, BACK_CHARMAP_VIEW_ID, LCD_START_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdFlashTextView titleView(lcd, TITLE_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY, false);
LcdFlashTextView capacityLabelView(lcd, CAPACITY_LABEL_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdTextValueView<2> capacityValueView(lcd, CAPACITY_VALUE_VIEW_ID, 11, LCD_AUTO_VERTICALLY, getCapacity, false);
LcdFlashTextView capacityUnitView(lcd, CAPACITY_UNIT_VIEW_ID, 13, LCD_AUTO_VERTICALLY, false);
LcdFlashTextView capacityDaysLabelView(lcd, CAPACITY_DAYS_LABEL_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdTextValueView<3> capacityDaysValueView(lcd, CAPACITY_DAYS_VALUE_VIEW_ID, 6, LCD_AUTO_VERTICALLY, getCapacityDays, false);
LcdFlashTextView capacityDaysUnitView(lcd, CAPACITY_DAYS_UNIT_VIEW_ID, 10, LCD_AUTO_VERTICALLY, false);

void initViews() {
  titleView.setText(R_TANK_SETTINGS_TITLE);
  capacityLabelView.setText(R_CAPACITY_LABEL);
  capacityUnitView.setText(R_CAPACITY_UNIT);
  capacityDaysLabelView.setText(R_CAPACITY_DAYS_LABEL);
  capacityDaysUnitView.setText(R_CAPACITY_DAYS_UNIT);
}

void onInit(LcdPage& page, LcdNavigator* navigator) {
  state.capacityL = settings.tankSettings.capacityL;

  uint32_t dailyConsumptionMl = 0;
  for (uint8_t i = 0; i < CHANNEL_COUNT; i++) {
    PumpingScheduler& scheduler = pumpingSchedulers[i];
    dailyConsumptionMl += scheduler.calculateDailyConsumptionMl();
  }
  state.dailyConsumptionMl = castToUInt16(dailyConsumptionMl);
  state.capacityDays = Tank::calculateCapacityDays(state.capacityL, state.dailyConsumptionMl);
}

void onTick(LcdPage& page, LcdNavigator* navigator) {
  if (enc.isTurn()) {
    const bool isRight = enc.isRight();

    if (page.getSelectedViewId() == capacityLabelView.getId() && capacityLabelView.isEditing()) {
      const int8_t step = (enc.isFast() ? FAST_STEP_L : DEFAULT_STEP_L) * (isRight ? 1 : -1);
      state.capacityL = stepValue<uint8_t>(state.capacityL, MIN_CAPACITY_L, MAX_CAPACITY_L, step);
      state.capacityDays = Tank::calculateCapacityDays(state.capacityL, state.dailyConsumptionMl);
    } else {
      isRight ? page.selectNextView() : page.selectPreviousView();
    }
  }

  if (enc.hasClicks(1)) {
    switch (page.getSelectedViewId()) {
      case BACK_CHARMAP_VIEW_ID:
        navigator->navigateBack();
        break;
      case CAPACITY_LABEL_VIEW_ID:
        !capacityLabelView.isEditing() ? capacityLabelView.beginEditing() : capacityLabelView.endEditing();
        break;
    }
  }
}

void onClose(LcdPage& page, LcdNavigator* navigator) {
  settings.tankSettings.capacityL = state.capacityL;
  SettingsStorage::save(settings);

  tank.setCapacityL(state.capacityL);
}

LcdView* row0[] = {&backCharmapView, &titleView};
LcdView* row1[] = {&capacityLabelView, &capacityValueView, &capacityUnitView};
LcdView* row2[] = {&capacityDaysLabelView, &capacityDaysValueView, &capacityDaysUnitView};
LcdPageRow rows[] = {
  LcdPageRow(row0),
  LcdPageRow(row1),
  LcdPageRow(row2),
};
LcdPageLayout layout(rows);
LcdPage page(lcd, TANK_SETTINGS_PAGE_ID, layout, onInit, onTick, onClose);
} // namespace TankSettingsPage