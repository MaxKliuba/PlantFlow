#include <Arduino.h>
#include <LcdUI.h>
#include <EncButton2.h>
#include "Pump.h"
#include "PageId.h"

extern LcdI2C lcd;
extern EncButton2<EB_ENCBTN> enc;
extern Pump pumps[];

namespace PumpConfigPage {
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

struct Config {
  bool isPumpEnabled;
  uint8_t pumpingIntervalDays;
  uint8_t pumpingDurationSec;
  uint16_t pumpingRateMlPerMin;
};

struct {
  uint8_t index = 0;
  Config config[PUMP_COUNT];
} state;

const char* getTitle() {
  static char buffer[9];
  snprintf(
    buffer,
    sizeof(buffer),
    "%cPUMP:%u%c",
    state.index == 0 ? '|' : '<',
    state.index,
    state.index + 1 == PUMP_COUNT ? '|' : '>');
  return buffer;
}

const bool isPumpEnabled() {
  return state.config[state.index].isPumpEnabled;
}

const char* getPumpSwitchLabel() {
  static char buffer[4];
  snprintf(buffer, sizeof(buffer), isPumpEnabled() ? "on" : "off");
  return buffer;
}

const char* getPumpingInterval() {
  static char buffer[3];
  snprintf(buffer, sizeof(buffer), "%2u", state.config[state.index].pumpingIntervalDays);
  return buffer;
}

const char* getPumpingDuration() {
  static char buffer[5];
  snprintf(buffer, sizeof(buffer), "%2u", state.config[state.index].pumpingDurationSec);
  return buffer;
}

const char* getPumpingRate() {
  static char buffer[5];
  snprintf(buffer, sizeof(buffer), "%4u", state.config[state.index].pumpingRateMlPerMin);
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
  pumpingIntervalLabelView.setText(F("Interval:"));
  pumpingIntervalUnitView.setText(F("d"));
  pumpingDurationLabelView.setText(F("Duration:"));
  pumpingDurationUnitView.setText(F("s"));
  pumpingRateLabelView.setText(F("Rate:"));
  pumpingRateUnitView.setText(F("ml/m"));
}

void onInit(LcdPage& page, ILcdNavigation* navigator) {
  state.index = navigator->hasArgument() ? navigator->getArgumentAs<uint8_t>() : 0;

  for (uint8_t i = 0; i < PUMP_COUNT; i++) {
    Pump& pump = pumps[i];
    Config& config = state.config[i];

    config.isPumpEnabled = pump.isEnabled();
    config.pumpingIntervalDays = pump.getPumpingIntervalDays();
    config.pumpingDurationSec = pump.getPumpingDurationSec();
    config.pumpingRateMlPerMin = pump.getPumpingRateMlPerMin();
  }
}

void onTick(LcdPage& page, ILcdNavigation* navigator) {
  if (enc.isTurn()) {
    if (page.getSelectedViewId() == titleView.getId() && titleView.isEditing() && PUMP_COUNT > 0) {
      if (enc.isRight()) {
        state.index = min(state.index + 1, PUMP_COUNT - 1);
      } else {
        state.index = max(state.index - 1, 0);
      }
    } else if (page.getSelectedViewId() == pumpingIntervalLabelView.getId() && pumpingIntervalLabelView.isEditing()) {
      const uint8_t step = enc.isFast() ? FAST_STEP : DEFAULT_STEP;
      if (enc.isRight()) {
        state.config[state.index].pumpingIntervalDays = min(state.config[state.index].pumpingIntervalDays + step, MAX_INTERVAL_DAYS);
      } else {
        state.config[state.index].pumpingIntervalDays = max(state.config[state.index].pumpingIntervalDays - step, MIN_INTERVAL_DAYS);
      }
    } else if (page.getSelectedViewId() == pumpingDurationLabelView.getId() && pumpingDurationLabelView.isEditing()) {
      const uint8_t step = enc.isFast() ? FAST_STEP : DEFAULT_STEP;
      if (enc.isRight()) {
        state.config[state.index].pumpingDurationSec = min(state.config[state.index].pumpingDurationSec + step, MAX_DURATION_SEC);
      } else {
        state.config[state.index].pumpingDurationSec = max(state.config[state.index].pumpingDurationSec - step, MIN_DURATION_SEC);
      }
    } else if (page.getSelectedViewId() == pumpingRateLabelView.getId() && pumpingRateLabelView.isEditing()) {
      const uint8_t step = enc.isFast() ? FAST_STEP_ML_PER_MIN : DEFAULT_STEP_ML_PER_MIN;
      if (enc.isRight()) {
        state.config[state.index].pumpingRateMlPerMin = min(state.config[state.index].pumpingRateMlPerMin + step, MAX_RATE_ML_PER_MIN);
      } else {
        state.config[state.index].pumpingRateMlPerMin = max(state.config[state.index].pumpingRateMlPerMin - step, MIN_RATE_ML_PER_MIN);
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
        state.config[state.index].isPumpEnabled = !state.config[state.index].isPumpEnabled;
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
    Config& config = state.config[i];

    pump.setEnabled(config.isPumpEnabled);
    pump.setPumpingIntervalDays(config.pumpingIntervalDays);
    pump.setPumpingDurationSec(config.pumpingDurationSec);
    pump.setPumpingRateMlPerMin(config.pumpingRateMlPerMin);

    // TODO : Save pump configuration to EEPROM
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
LcdPage page(lcd, PUMP_CONFIG_PAGE_ID, layout, onInit, onTick, onClose, false);
}; // namespace PumpConfigPage