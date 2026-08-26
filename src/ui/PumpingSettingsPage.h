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
#include "domain/Pump.h"
#include "domain/PumpingScheduler.h"

extern LcdI2C lcd;
extern EncButton2<EB_ENCBTN> enc;
extern Settings settings;
extern Pump pumps[];
extern PumpingScheduler pumpingSchedulers[];

namespace PumpingSettingsPage {
enum ViewId : uint8_t {
  BACK_CHARMAP_VIEW_ID,
  TITLE_VIEW_ID,
  PUMPING_SWITCH_VIEW_ID,
  PUMPING_SWITCH_LABEL_VIEW_ID,
  PUMPING_INTERFAL_LABEL_VIEW_ID,
  PUMPING_INTERVAL_VIEW_ID,
  PUMPING_INTERVAL_UNIT_VIEW_ID,
  PUMPING_DURATION_LABEL_VIEW_ID,
  PUMPING_DURATION_VIEW_ID,
  PUMPING_DURATION_UNIT_VIEW_ID,
  PUMPING_RATE_LABEL_VIEW_ID,
  PUMPING_RATE_VIEW_ID,
  PUMPING_RATE_UNIT_VIEW_ID,
};

constexpr uint8_t MIN_INTERVAL_DAYS = 1;
constexpr uint8_t MAX_INTERVAL_DAYS = 99;
constexpr uint8_t MIN_DURATION_SEC = 1;
constexpr uint8_t MAX_DURATION_SEC = 99;
constexpr uint8_t DEFAULT_STEP = 1;
constexpr uint8_t FAST_STEP = 5;
constexpr uint8_t MIN_RATE_ML_PER_MIN = 10;
constexpr uint16_t MAX_RATE_ML_PER_MIN = 9990;
constexpr uint8_t DEFAULT_STEP_ML_PER_MIN = 10;
constexpr uint8_t FAST_STEP_ML_PER_MIN = 50;

struct TempPumpingSettings {
  bool enabled;
  uint8_t intervalDays;
  uint8_t durationSec;
  uint16_t rateMlPerMin;
};

struct {
  uint8_t channelIndex = 0;
  bool isDurationCalibrating = false;
  uint32_t calibrationStartedAt = 0;
  TempPumpingSettings tempPumpingSettings[CHANNEL_COUNT];
} state;

const char* getTitle() {
  static char buffer[7];
  snprintf(
    buffer,
    sizeof(buffer),
    "%c%s%u%c",
    state.channelIndex == 0 ? R_TITLE_DECORATOR : R_TITLE_DECORATOR_PREV,
    R_CHANNEL_TITLE,
    state.channelIndex + 1,
    state.channelIndex + 1 == CHANNEL_COUNT ? R_TITLE_DECORATOR : R_TITLE_DECORATOR_NEXT);
  return buffer;
}

const bool isPumpingEnabled() {
  return state.tempPumpingSettings[state.channelIndex].enabled;
}

const char* getPumpingStatus() {
  return isPumpingEnabled() ? R_PUMPING_SWITCH_ON_LABEL : R_PUMPING_SWITCH_OFF_LABEL;
}

const char* getPumpingInterval() {
  static char buffer[3];
  snprintf(buffer, sizeof(buffer), "%2u", state.tempPumpingSettings[state.channelIndex].intervalDays);
  return buffer;
}

const char* getPumpingDuration() {
  static char buffer[3];
  snprintf(buffer, sizeof(buffer), "%2u", state.tempPumpingSettings[state.channelIndex].durationSec);
  return buffer;
}

const char* getPumpingRate() {
  static char buffer[5];
  snprintf(buffer, sizeof(buffer), "%4u", state.tempPumpingSettings[state.channelIndex].rateMlPerMin);
  return buffer;
}

LcdBackCharmapView backCharmapView(lcd, BACK_CHARMAP_VIEW_ID, LCD_START_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdTextValueView<6> titleView(lcd, TITLE_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY, getTitle, CHANNEL_COUNT > 1);
LcdSwitchView pumpingSwitchView(lcd, PUMPING_SWITCH_VIEW_ID, 1, LCD_AUTO_VERTICALLY, isPumpingEnabled);
LcdTextValueView<3> pumpingSwitchLabelView(lcd, PUMPING_SWITCH_LABEL_VIEW_ID, 4, LCD_AUTO_VERTICALLY, getPumpingStatus, false);
LcdFlashTextView pumpingIntervalLabelView(lcd, PUMPING_INTERFAL_LABEL_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdTextValueView<2> pumpingIntervalView(lcd, PUMPING_INTERVAL_VIEW_ID, 11, LCD_AUTO_VERTICALLY, getPumpingInterval, false);
LcdFlashTextView pumpingIntervalUnitView(lcd, PUMPING_INTERVAL_UNIT_VIEW_ID, 13, LCD_AUTO_VERTICALLY, false);
LcdFlashTextView pumpingDurationLabelView(lcd, PUMPING_DURATION_LABEL_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdTextValueView<2> pumpingDurationView(lcd, PUMPING_DURATION_VIEW_ID, 11, LCD_AUTO_VERTICALLY, getPumpingDuration, false);
LcdFlashTextView pumpingDurationUnitView(lcd, PUMPING_DURATION_UNIT_VIEW_ID, 13, LCD_AUTO_VERTICALLY, false);
LcdFlashTextView pumpingRateLabelView(lcd, PUMPING_RATE_LABEL_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdTextValueView<4> pumpingRateView(lcd, PUMPING_RATE_VIEW_ID, 7, LCD_AUTO_VERTICALLY, getPumpingRate, false);
LcdFlashTextView pumpingRateUnitView(lcd, PUMPING_RATE_UNIT_VIEW_ID, 11, LCD_AUTO_VERTICALLY, false);

void initViews() {
  pumpingIntervalLabelView.setText(R_PUMPING_INTERVAL_LABEL);
  pumpingIntervalUnitView.setText(R_PUMPING_INTERVAL_UNIT);
  pumpingDurationLabelView.setText(R_PUMPING_DURATION_LABEL);
  pumpingDurationUnitView.setText(R_PUMPING_DURATION_UNIT);
  pumpingRateLabelView.setText(R_PUMPING_RATE_LABEL);
  pumpingRateUnitView.setText(R_PUMPING_RATE_UNIT);
}

void onInit(LcdPage& page, LcdNavigator* navigator) {
  state.channelIndex = navigator->hasArgument() ? navigator->getArgumentAs<uint8_t>() : 0;
  state.isDurationCalibrating = false;

  for (uint8_t i = 0; i < CHANNEL_COUNT; i++) {
    TempPumpingSettings& tempPumpingSettings = state.tempPumpingSettings[i];
    const PumpingSettings& pumpingSettings = settings.pumpingSettings[i];
    tempPumpingSettings.enabled = pumpingSettings.enabled;
    tempPumpingSettings.intervalDays = pumpingSettings.intervalDays;
    tempPumpingSettings.durationSec = pumpingSettings.durationSec;
    tempPumpingSettings.rateMlPerMin = pumpingSettings.rateMlPerMin;
  }
}

void onTick(LcdPage& page, LcdNavigator* navigator) {
  if (enc.isTurn()) {
    const bool isRight = enc.isRight();
    const int8_t dir = isRight ? 1 : -1;

    if (page.getSelectedViewId() == titleView.getId() && titleView.isEditing() && CHANNEL_COUNT > 0) {
      state.channelIndex = stepValue<uint8_t>(state.channelIndex, 0, CHANNEL_COUNT - 1, dir);
    } else if (page.getSelectedViewId() == pumpingIntervalLabelView.getId() && pumpingIntervalLabelView.isEditing()) {
      const int8_t step = (enc.isFast() ? FAST_STEP : DEFAULT_STEP) * dir;
      uint8_t& pumpingIntervalDays = state.tempPumpingSettings[state.channelIndex].intervalDays;
      pumpingIntervalDays = stepValue<uint8_t>(pumpingIntervalDays, MIN_INTERVAL_DAYS, MAX_INTERVAL_DAYS, step);
    } else if (page.getSelectedViewId() == pumpingDurationLabelView.getId() && pumpingDurationLabelView.isEditing()) {
      const int8_t step = (enc.isFast() ? FAST_STEP : DEFAULT_STEP) * dir;
      uint8_t& pumpingDurationSec = state.tempPumpingSettings[state.channelIndex].durationSec;
      pumpingDurationSec = stepValue<uint8_t>(pumpingDurationSec, MIN_DURATION_SEC, MAX_DURATION_SEC, step);
    } else if (page.getSelectedViewId() == pumpingRateLabelView.getId() && pumpingRateLabelView.isEditing()) {
      const int8_t step = (enc.isFast() ? FAST_STEP_ML_PER_MIN : DEFAULT_STEP_ML_PER_MIN) * dir;
      uint16_t& pumpingRateMlPerMin = state.tempPumpingSettings[state.channelIndex].rateMlPerMin;
      pumpingRateMlPerMin = stepValue<uint16_t>(pumpingRateMlPerMin, MIN_RATE_ML_PER_MIN, MAX_RATE_ML_PER_MIN, step);
    } else if (!enc.isHold()) {
      isRight ? page.selectNextView() : page.selectPreviousView();
    }
  }

  if (enc.hasClicks(1)) {
    switch (page.getSelectedViewId()) {
      case BACK_CHARMAP_VIEW_ID:
        navigator->navigateBack(state.channelIndex);
        break;
      case TITLE_VIEW_ID:
        if (CHANNEL_COUNT > 1) {
          !titleView.isEditing() ? titleView.beginEditing() : titleView.endEditing();
        }
        break;
      case PUMPING_SWITCH_VIEW_ID:
        state.tempPumpingSettings[state.channelIndex].enabled = !state.tempPumpingSettings[state.channelIndex].enabled;
        break;
      case PUMPING_INTERFAL_LABEL_VIEW_ID:
        !pumpingIntervalLabelView.isEditing() ? pumpingIntervalLabelView.beginEditing() : pumpingIntervalLabelView.endEditing();
        break;
      case PUMPING_DURATION_LABEL_VIEW_ID:
        !pumpingDurationLabelView.isEditing() ? pumpingDurationLabelView.beginEditing() : pumpingDurationLabelView.endEditing();
        break;
      case PUMPING_RATE_LABEL_VIEW_ID:
        !pumpingRateLabelView.isEditing() ? pumpingRateLabelView.beginEditing() : pumpingRateLabelView.endEditing();
        break;
    }
  }

  if (enc.isHeld()) {
    switch (page.getSelectedViewId()) {
      case PUMPING_DURATION_LABEL_VIEW_ID:
        pumpingDurationLabelView.beginEditing();
        pumps[state.channelIndex].turnOn();
        state.calibrationStartedAt = millis();
        state.isDurationCalibrating = true;
        break;
    }
  }

  if (enc.isRelease()) {
    switch (page.getSelectedViewId()) {
      case PUMPING_DURATION_LABEL_VIEW_ID:
        if (state.isDurationCalibrating) {
          pumpingDurationLabelView.endEditing();
          pumps[state.channelIndex].turnOff();
          state.isDurationCalibrating = false;
        }
        break;
    }
  }

  if (state.isDurationCalibrating) {
    state.tempPumpingSettings[state.channelIndex].durationSec =
      castTo<uint8_t>((millis() - state.calibrationStartedAt) / 1000, MAX_DURATION_SEC);
  }
}

void onClose(LcdPage& page, LcdNavigator* navigator) {
  for (uint8_t i = 0; i < CHANNEL_COUNT; i++) {
    const TempPumpingSettings& tempPumpingSettings = state.tempPumpingSettings[i];

    PumpingSettings& pumpingSetting = settings.pumpingSettings[i];
    pumpingSetting.enabled = tempPumpingSettings.enabled;
    pumpingSetting.intervalDays = tempPumpingSettings.intervalDays;
    pumpingSetting.durationSec = tempPumpingSettings.durationSec;
    pumpingSetting.rateMlPerMin = tempPumpingSettings.rateMlPerMin;

    Pump& pump = pumps[i];
    pump.turnOff();
    pump.setRateMlPerMin(pumpingSetting.rateMlPerMin);

    PumpingScheduler& scheduler = pumpingSchedulers[i];
    scheduler.setEnabled(pumpingSetting.enabled);
    scheduler.setIntervalDays(pumpingSetting.intervalDays);
    scheduler.setDurationSec(pumpingSetting.durationSec);
  }
  SettingsStorage::save(settings);
}

LcdView* row0[] = {&backCharmapView, &titleView};
LcdView* row1[] = {&pumpingSwitchView, &pumpingSwitchLabelView};
LcdView* row2[] = {&pumpingIntervalLabelView, &pumpingIntervalView, &pumpingIntervalUnitView};
LcdView* row3[] = {&pumpingDurationLabelView, &pumpingDurationView, &pumpingDurationUnitView};
LcdView* row4[] = {&pumpingRateLabelView, &pumpingRateView, &pumpingRateUnitView};
LcdPageRow rows[] = {
  LcdPageRow(row0),
  LcdPageRow(row1),
  LcdPageRow(row2),
  LcdPageRow(row3),
  LcdPageRow(row4),
};
LcdPageLayout layout(rows);
LcdPage page(lcd, PUMPING_SETTINGS_PAGE_ID, layout, onInit, onTick, onClose);
} // namespace PumpingSettingsPage