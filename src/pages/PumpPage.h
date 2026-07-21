#include <Arduino.h>
#include <LcdUI.h>
#include <EncButton2.h>
#include "Pump.h"
#include "PageId.h"
#include "StringRes.h"
#include "Utils.h"

extern LcdI2C lcd;
extern EncButton2<EB_ENCBTN> enc;
extern Pump pumps[];

namespace PumpPage {
enum ViewId : uint8_t {
  MENU_CHARMAP_VIEW_ID,
  TITLE_VIEW_ID,
  SETTINGS_CHARMAP_VIEW_ID,
  NEXT_PUMPING_LABEL_VIEW_ID,
  NEXT_PUMPING_VIEW_ID,
  PUMPING_INTERVAL_VIEW_ID,
  PUMPING_DURATION_VIEW_ID,
  PUMP_SETTINGS_VIEW_ID,
  START_PUMPING_BUTTON_VIEW_ID,
};

constexpr uint32_t MS_PER_SECOND = 1000UL;
constexpr uint32_t MS_PER_MINUTE = 60UL * MS_PER_SECOND;
constexpr uint32_t MS_PER_HOUR = 60UL * MS_PER_MINUTE;
constexpr uint32_t MS_PER_DAY = 24UL * MS_PER_HOUR;

struct {
  uint8_t pumpIndex = 0;
} state;

const char* getTitle() {
  static char buffer[9];
  snprintf(
    buffer,
    sizeof(buffer),
    "%c%s%u%c",
    state.pumpIndex == 0 ? R_TITLE_DECORATOR : R_TITLE_DECORATOR_PREV,
    R_PUMP_TITLE,
    state.pumpIndex,
    state.pumpIndex + 1 == PUMP_COUNT ? R_TITLE_DECORATOR : R_TITLE_DECORATOR_NEXT);
  return buffer;
}

const char* getTimeUntilNextPumping() {
  Pump& pump = pumps[state.pumpIndex];

  if (!pump.isEnabled()) {
    return R_PUMPING_OFF_VALUE;
  }

  const uint32_t timestampMs = pump.calculateTimeUntilNextPumpingMs();
  const uint8_t days = timestampMs / MS_PER_DAY;
  const uint8_t hours = (timestampMs % MS_PER_DAY) / MS_PER_HOUR;
  const uint8_t minutes = (timestampMs % MS_PER_HOUR) / MS_PER_MINUTE;
  const uint8_t seconds = (timestampMs % MS_PER_MINUTE) / MS_PER_SECOND;

  uint8_t time;
  char unit;

  if (days >= 1) {
    time = days;
    unit = R_DAYS;
  } else if (hours >= 1) {
    time = hours;
    unit = R_HOURS;
  } else if (minutes >= 1) {
    time = minutes;
    unit = R_MINUTES;
  } else {
    time = seconds;
    unit = R_SECONDS;
  }

  static char buffer[5];
  snprintf(
    buffer,
    sizeof(buffer),
    "%u%c%c",
    time,
    unit,
    unit != R_SECONDS ? '+' : ' ');

  return buffer;
}

const char* getPumpSettings() {
  Pump& pump = pumps[state.pumpIndex];

  static char buffer[12];
  snprintf(
    buffer,
    sizeof(buffer),
    "%s%u%c %s%u%c",
    R_PUMPING_INTERVAL_SHORT_LABEL,
    pump.getPumpingIntervalDays(),
    R_DAYS,
    R_PUMPING_DURATION_SHORT_LABEL,
    pump.getPumpingDurationSec(),
    R_SECONDS);

  return buffer;
}

LcdMenuCharmapView menuCharmapView(lcd, MENU_CHARMAP_VIEW_ID, LCD_START_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdTextValueView<8> titleView(lcd, TITLE_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY, getTitle);
LcdSettingsCharmapView settingsCharmapView(lcd, SETTINGS_CHARMAP_VIEW_ID, LCD_END_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdFlashTextView nextPumpingLabelView(lcd, NEXT_PUMPING_LABEL_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdTextValueView<4> nextPumpingView(lcd, NEXT_PUMPING_VIEW_ID, 7, LCD_AUTO_VERTICALLY, getTimeUntilNextPumping, false);
LcdTextValueView<11> pumpSettingsView(lcd, PUMP_SETTINGS_VIEW_ID, 1, LCD_AUTO_VERTICALLY, getPumpSettings);
LcdFlashTextView startPumpingButtonView(lcd, START_PUMPING_BUTTON_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY);

void initViews() {
  nextPumpingLabelView.setText(R_NEXT_PUMPING_LABEL);
  startPumpingButtonView.setText(R_START_PUMPING_BUTTON);
}

void onInit(LcdPage& page, ILcdNavigation* navigator) {
  state.pumpIndex = navigator->hasArgument() ? navigator->getArgumentAs<uint8_t>() : 0;
}

void onTick(LcdPage& page, ILcdNavigation* navigator) {
  if (enc.isTurn()) {
    if (page.getSelectedViewId() == titleView.getId() && titleView.isEditing() && PUMP_COUNT > 0) {
      const int8_t step = enc.isRight() ? 1 : -1;
      state.pumpIndex = stepValue<uint8_t>(state.pumpIndex, 0, PUMP_COUNT - 1, step);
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
      case MENU_CHARMAP_VIEW_ID:
        navigator->navigateTo(MENU_PAGE_ID);
        break;
      case TITLE_VIEW_ID:
        !titleView.isEditing() ? titleView.beginEditing() : titleView.endEditing();
        break;
      case SETTINGS_CHARMAP_VIEW_ID:
        navigator->navigateTo(PUMP_SETTINGS_PAGE_ID, ILcdNavigation::asArgument(state.pumpIndex));
        break;
      case START_PUMPING_BUTTON_VIEW_ID:
        // TODO: Start pumping
        break;
    }
  }
}

LcdView* row0[] = {&menuCharmapView, &titleView, &settingsCharmapView};
LcdView* row1[] = {&nextPumpingLabelView, &nextPumpingView};
LcdView* row2[] = {&pumpSettingsView};
LcdView* row3[] = {&startPumpingButtonView};
LcdPageRow rows[] = {
  LcdPageRow(row0),
  LcdPageRow(row1),
  LcdPageRow(row2),
  LcdPageRow(row3),

};
LcdPageLayout layout(rows);
LcdPage page(lcd, PUMP_PAGE_ID, layout, onInit, onTick);
}