#include <Arduino.h>
#include <LcdUI.h>
#include <EncButton2.h>
#include "Pump.h"
#include "PageId.h"
#include "StringRes.h"
#include "Utils.h"

extern LcdI2C lcd;
extern EncButton2<EB_ENCBTN> enc;
extern Settings settings;
extern Pump pumps[];

namespace PumpSettingsPage {
enum ViewId : uint8_t {
  BACK_CHARMAP_VIEW_ID,
  TITLE_VIEW_ID,
  PUMP_SWITCH_VIEW_ID,
  PUMP_SWITCH_LABEL_VIEW_ID,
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

struct TempSettings {
  bool isPumpEnabled;
  uint8_t pumpingIntervalDays;
  uint8_t pumpingDurationSec;
  uint16_t pumpingRateMlPerMin;
};

struct {
  uint8_t pumpIndex = 0;
  bool isCalibrating = false;
  uint32_t calibrationStartedAt = 0;
  TempSettings tempSettings[PUMP_COUNT];
} state;

const char* getTitle() {
  static char buffer[9];
  snprintf(
    buffer,
    sizeof(buffer),
    "%c%s%u%c",
    state.pumpIndex == 0 ? R_TITLE_DECORATOR : R_TITLE_DECORATOR_PREV,
    R_PUMP_TITLE,
    state.pumpIndex + 1,
    state.pumpIndex + 1 == PUMP_COUNT ? R_TITLE_DECORATOR : R_TITLE_DECORATOR_NEXT);
  return buffer;
}

const bool isPumpEnabled() {
  return state.tempSettings[state.pumpIndex].isPumpEnabled;
}

const char* getPumpSwitchText() {
  return isPumpEnabled() ? R_PUMP_SWITCH_ON_LABEL : R_PUMP_SWITCH_OFF_LABEL;
}

const char* getPumpingInterval() {
  static char buffer[3];
  snprintf(buffer, sizeof(buffer), "%2u", state.tempSettings[state.pumpIndex].pumpingIntervalDays);
  return buffer;
}

const char* getPumpingDuration() {
  static char buffer[3];
  snprintf(buffer, sizeof(buffer), "%2u", state.tempSettings[state.pumpIndex].pumpingDurationSec);
  return buffer;
}

const char* getPumpingRate() {
  static char buffer[5];
  snprintf(buffer, sizeof(buffer), "%4u", state.tempSettings[state.pumpIndex].pumpingRateMlPerMin);
  return buffer;
}

LcdBackCharmapView backCharmapView(lcd, BACK_CHARMAP_VIEW_ID, LCD_START_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdTextValueView<8> titleView(lcd, TITLE_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY, getTitle, PUMP_COUNT > 1);
LcdSwitchView pumpSwitchView(lcd, PUMP_SWITCH_VIEW_ID, 1, LCD_AUTO_VERTICALLY, isPumpEnabled);
LcdTextValueView<3> pumpSwitchLabelView(lcd, PUMP_SWITCH_LABEL_VIEW_ID, 4, LCD_AUTO_VERTICALLY, getPumpSwitchText, false);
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

void onInit(LcdPage& page, ILcdNavigation* navigator) {
  state.pumpIndex = navigator->hasArgument() ? navigator->getArgumentAs<uint8_t>() : 0;
  state.isCalibrating = false;

  for (uint8_t i = 0; i < PUMP_COUNT; i++) {
    const Pump& pump = pumps[i];
    TempSettings& tempSettings = state.tempSettings[i];

    tempSettings.isPumpEnabled = pump.isEnabled();
    tempSettings.pumpingIntervalDays = pump.getPumpingIntervalDays();
    tempSettings.pumpingDurationSec = pump.getPumpingDurationSec();
    tempSettings.pumpingRateMlPerMin = pump.getPumpingRateMlPerMin();
  }
}

void onTick(LcdPage& page, ILcdNavigation* navigator) {
  if (enc.isTurn()) {
    if (page.getSelectedViewId() == titleView.getId() && titleView.isEditing() && PUMP_COUNT > 0) {
      const int8_t step = enc.isRight() ? 1 : -1;
      state.pumpIndex = stepValue<uint8_t>(state.pumpIndex, 0, PUMP_COUNT - 1, step);
    } else if (page.getSelectedViewId() == pumpingIntervalLabelView.getId() && pumpingIntervalLabelView.isEditing()) {
      const int8_t step = (enc.isFast() ? FAST_STEP : DEFAULT_STEP) * (enc.isRight() ? 1 : -1);
      uint8_t& pumpingIntervalDays = state.tempSettings[state.pumpIndex].pumpingIntervalDays;
      pumpingIntervalDays = stepValue<uint8_t>(pumpingIntervalDays, MIN_INTERVAL_DAYS, MAX_INTERVAL_DAYS, step);
    } else if (page.getSelectedViewId() == pumpingDurationLabelView.getId() && pumpingDurationLabelView.isEditing()) {
      const int8_t step = (enc.isFast() ? FAST_STEP : DEFAULT_STEP) * (enc.isRight() ? 1 : -1);
      uint8_t& pumpingDurationSec = state.tempSettings[state.pumpIndex].pumpingDurationSec;
      pumpingDurationSec = stepValue<uint8_t>(pumpingDurationSec, MIN_DURATION_SEC, MAX_DURATION_SEC, step);
    } else if (page.getSelectedViewId() == pumpingRateLabelView.getId() && pumpingRateLabelView.isEditing()) {
      const int8_t step = (enc.isFast() ? FAST_STEP_ML_PER_MIN : DEFAULT_STEP_ML_PER_MIN) * (enc.isRight() ? 1 : -1);
      uint16_t& pumpingRateMlPerMin = state.tempSettings[state.pumpIndex].pumpingRateMlPerMin;
      pumpingRateMlPerMin = stepValue<uint16_t>(pumpingRateMlPerMin, MIN_RATE_ML_PER_MIN, MAX_RATE_ML_PER_MIN, step);
    } else if (!enc.isHold()) {
      enc.isRight() ? page.nextView() : page.prevView();
    }
  }

  if (enc.hasClicks(1)) {
    switch (page.getSelectedViewId()) {
      case BACK_CHARMAP_VIEW_ID:
        navigator->navigateBack(ILcdNavigation::asArgument(state.pumpIndex));
        break;
      case TITLE_VIEW_ID:
        !titleView.isEditing() ? titleView.beginEditing() : titleView.endEditing();
        break;
      case PUMP_SWITCH_VIEW_ID:
        state.tempSettings[state.pumpIndex].isPumpEnabled = !state.tempSettings[state.pumpIndex].isPumpEnabled;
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
        pumps[state.pumpIndex].startPumping();
        state.calibrationStartedAt = millis();
        state.isCalibrating = true;
        break;
    }
  }

  if (enc.isRelease()) {
    switch (page.getSelectedViewId()) {
      case PUMPING_DURATION_LABEL_VIEW_ID:
        if (state.isCalibrating) {
          pumpingDurationLabelView.endEditing();
          pumps[state.pumpIndex].stopPumping();
          state.isCalibrating = false;
        }
        break;
    }
  }

  if (state.isCalibrating) {
    state.tempSettings[state.pumpIndex].pumpingDurationSec =
      castTo<uint8_t>((millis() - state.calibrationStartedAt) / 1000, MAX_DURATION_SEC);
  }
}

void onClose(LcdPage& page, ILcdNavigation* navigator) {
  for (uint8_t i = 0; i < PUMP_COUNT; i++) {
    Pump& pump = pumps[i];
    const TempSettings& tempSettings = state.tempSettings[i];
    PumpSettings& pumpSettings = settings.pumpSettings[i];

    if (pump.isPumping()) {
      pump.stopPumping();
    }

    pump.setEnabled(tempSettings.isPumpEnabled);
    pump.setPumpingIntervalDays(tempSettings.pumpingIntervalDays);
    pump.setPumpingDurationSec(tempSettings.pumpingDurationSec);
    pump.setPumpingRateMlPerMin(tempSettings.pumpingRateMlPerMin);

    pumpSettings.enabled = tempSettings.isPumpEnabled;
    pumpSettings.pumpingIntervalDays = tempSettings.pumpingIntervalDays;
    pumpSettings.pumpingDurationSec = tempSettings.pumpingDurationSec;
    pumpSettings.pumpingRateMlPerMin = tempSettings.pumpingRateMlPerMin;
  }
  SettingsStorage::save(settings);
}

LcdView* row0[] = {&backCharmapView, &titleView};
LcdView* row1[] = {&pumpSwitchView, &pumpSwitchLabelView};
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
LcdPage page(lcd, PUMP_SETTINGS_PAGE_ID, layout, onInit, onTick, onClose);
} // namespace PumpSettingsPage