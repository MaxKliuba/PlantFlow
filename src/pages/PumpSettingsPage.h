#include <Arduino.h>
#include <LcdUI.h>
#include <EncButton2.h>
#include "Pump.h"
#include "PageId.h"
#include "StringRes.h"

extern LcdI2C lcd;
extern EncButton2<EB_ENCBTN> enc;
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
constexpr uint8_t MIN_RATE_ML_PER_MIN = 1;
constexpr uint16_t MAX_RATE_ML_PER_MIN = 9999;
constexpr uint8_t DEFAULT_STEP_ML_PER_MIN = 10;
constexpr uint8_t FAST_STEP_ML_PER_MIN = 50;

struct PumpSettings {
  bool isPumpEnabled;
  uint8_t pumpingIntervalDays;
  uint8_t pumpingDurationSec;
  uint16_t pumpingRateMlPerMin;
};

struct {
  uint8_t pumpIndex = 0;
  PumpSettings pumpSettings[PUMP_COUNT];
} state;

const char* getTitle() {
  static char buffer[9];
  snprintf(
    buffer,
    sizeof(buffer),
    "%c%s%u%c",
    state.pumpIndex == 0 ? R_TITLE_DECORATOR : R_TITLE_DECORATOR_PREV,
    R_PUMP_SETTINGS_TITLE,
    state.pumpIndex,
    state.pumpIndex + 1 == PUMP_COUNT ? R_TITLE_DECORATOR : R_TITLE_DECORATOR_NEXT);
  return buffer;
}

const bool isPumpEnabled() {
  return state.pumpSettings[state.pumpIndex].isPumpEnabled;
}

const char* getPumpSwitchLabel() {
  return isPumpEnabled() ? R_PUMP_SWITCH_ON_LABEL : R_PUMP_SWITCH_OFF_LABEL;
}

const char* getPumpingInterval() {
  static char buffer[3];
  snprintf(buffer, sizeof(buffer), "%2u", state.pumpSettings[state.pumpIndex].pumpingIntervalDays);
  return buffer;
}

const char* getPumpingDuration() {
  static char buffer[5];
  snprintf(buffer, sizeof(buffer), "%2u", state.pumpSettings[state.pumpIndex].pumpingDurationSec);
  return buffer;
}

const char* getPumpingRate() {
  static char buffer[5];
  snprintf(buffer, sizeof(buffer), "%4u", state.pumpSettings[state.pumpIndex].pumpingRateMlPerMin);
  return buffer;
}

LcdBackCharmapView backCharmapView(lcd, BACK_CHARMAP_VIEW_ID, LCD_START_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdTextValueView<8> titleView(lcd, TITLE_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY, getTitle);
LcdSwitchView pumpSwitchView(lcd, PUMP_SWITCH_VIEW_ID, 1, LCD_AUTO_VERTICALLY, isPumpEnabled);
LcdTextValueView<3> pumpSwitchLabelView(lcd, PUMP_SWITCH_LABEL_VIEW_ID, 4, LCD_AUTO_VERTICALLY, getPumpSwitchLabel, false);
LcdFlashTextView pumpingIntervalLabelView(lcd, PUMPING_INTERFAL_LABEL_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdTextValueView<2> pumpingIntervalView(lcd, PUMPING_INTERVAL_VIEW_ID, 11, LCD_AUTO_VERTICALLY, getPumpingInterval, false);
LcdFlashTextView pumpingIntervalUnitView(lcd, PUMPING_INTERVAL_UNIT_VIEW_ID, 13, LCD_AUTO_VERTICALLY, false);
LcdFlashTextView pumpingDurationLabelView(lcd, PUMPING_DURATION_LABEL_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdTextValueView<2> pumpingDurationView(lcd, PUMPING_DURATION_VIEW_ID, 11, LCD_AUTO_VERTICALLY, getPumpingDuration, false);
LcdFlashTextView pumpingDurationUnitView(lcd, PUMPING_DURATION_UNIT_VIEW_ID, 13, LCD_AUTO_VERTICALLY, false);
LcdFlashTextView pumpingRateLabelView(lcd, PUMPING_RATE_LABEL_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdTextValueView<4> pumpingRateView(lcd, PUMPING_RATE_VIEW_ID, 7, LCD_AUTO_VERTICALLY, getPumpingRate, false);
LcdFlashTextView pumpingRateUnitView(lcd, PUMPING_RATE_UNIT_VIEW_ID, 12, LCD_AUTO_VERTICALLY, false);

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

  for (uint8_t i = 0; i < PUMP_COUNT; i++) {
    Pump& pump = pumps[i];
    PumpSettings& pumpSettings = state.pumpSettings[i];

    pumpSettings.isPumpEnabled = pump.isEnabled();
    pumpSettings.pumpingIntervalDays = pump.getPumpingIntervalDays();
    pumpSettings.pumpingDurationSec = pump.getPumpingDurationSec();
    pumpSettings.pumpingRateMlPerMin = pump.getPumpingRateMlPerMin();
  }
}

void onTick(LcdPage& page, ILcdNavigation* navigator) {
  if (enc.isTurn()) {
    if (page.getSelectedViewId() == titleView.getId() && titleView.isEditing() && PUMP_COUNT > 0) {
      if (enc.isRight()) {
        state.pumpIndex = min(state.pumpIndex + 1, PUMP_COUNT - 1);
      } else {
        state.pumpIndex = max(state.pumpIndex - 1, 0);
      }
    } else if (page.getSelectedViewId() == pumpingIntervalLabelView.getId() && pumpingIntervalLabelView.isEditing()) {
      const uint8_t step = enc.isFast() ? FAST_STEP : DEFAULT_STEP;
      if (enc.isRight()) {
        state.pumpSettings[state.pumpIndex].pumpingIntervalDays = min(state.pumpSettings[state.pumpIndex].pumpingIntervalDays + step, MAX_INTERVAL_DAYS);
      } else {
        state.pumpSettings[state.pumpIndex].pumpingIntervalDays = max(state.pumpSettings[state.pumpIndex].pumpingIntervalDays - step, MIN_INTERVAL_DAYS);
      }
    } else if (page.getSelectedViewId() == pumpingDurationLabelView.getId() && pumpingDurationLabelView.isEditing()) {
      const uint8_t step = enc.isFast() ? FAST_STEP : DEFAULT_STEP;
      if (enc.isRight()) {
        state.pumpSettings[state.pumpIndex].pumpingDurationSec = min(state.pumpSettings[state.pumpIndex].pumpingDurationSec + step, MAX_DURATION_SEC);
      } else {
        state.pumpSettings[state.pumpIndex].pumpingDurationSec = max(state.pumpSettings[state.pumpIndex].pumpingDurationSec - step, MIN_DURATION_SEC);
      }
    } else if (page.getSelectedViewId() == pumpingRateLabelView.getId() && pumpingRateLabelView.isEditing()) {
      const uint8_t step = enc.isFast() ? FAST_STEP_ML_PER_MIN : DEFAULT_STEP_ML_PER_MIN;
      if (enc.isRight()) {
        state.pumpSettings[state.pumpIndex].pumpingRateMlPerMin = min(state.pumpSettings[state.pumpIndex].pumpingRateMlPerMin + step, MAX_RATE_ML_PER_MIN);
      } else {
        state.pumpSettings[state.pumpIndex].pumpingRateMlPerMin = max(state.pumpSettings[state.pumpIndex].pumpingRateMlPerMin - step, MIN_RATE_ML_PER_MIN);
      }
    } else {
      if (enc.isRight()) {
        page.nextView();
      } else {
        page.prevView();
      }
    }
  }

  if (enc.hasClicks(1)) {
    switch (page.getSelectedViewId()) {
      case BACK_CHARMAP_VIEW_ID:
        navigator->navigateBack();
        break;
      case TITLE_VIEW_ID:
        !titleView.isEditing() ? titleView.beginEditing() : titleView.endEditing();
        break;
      case PUMP_SWITCH_VIEW_ID:
        state.pumpSettings[state.pumpIndex].isPumpEnabled = !state.pumpSettings[state.pumpIndex].isPumpEnabled;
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
}

void onClose(LcdPage& page, ILcdNavigation* navigator) {
  for (uint8_t i = 0; i < PUMP_COUNT; i++) {
    Pump& pump = pumps[i];
    PumpSettings& pumpSettings = state.pumpSettings[i];

    pump.setEnabled(pumpSettings.isPumpEnabled);
    pump.setPumpingIntervalDays(pumpSettings.pumpingIntervalDays);
    pump.setPumpingDurationSec(pumpSettings.pumpingDurationSec);
    pump.setPumpingRateMlPerMin(pumpSettings.pumpingRateMlPerMin);

    // TODO: Save pump configuration to EEPROM
  }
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
LcdPage page(lcd, PUMP_SETTINGS_PAGE_ID, layout, onInit, onTick, onClose, false);
}; // namespace PumpSettingsPage