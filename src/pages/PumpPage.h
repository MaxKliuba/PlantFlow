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
  PUMPING_STATUS_LABEL_VIEW_ID,
  PUMPING_STATUS_VIEW_ID,
  PUMPING_BUTTON_VIEW_ID,
};

constexpr uint32_t MS_PER_SECOND = 1000UL;
constexpr uint32_t MS_PER_MINUTE = 60UL * MS_PER_SECOND;
constexpr uint32_t MS_PER_HOUR = 60UL * MS_PER_MINUTE;
constexpr uint32_t MS_PER_DAY = 24UL * MS_PER_HOUR;

struct {
  uint8_t pumpIndex = 0;
  bool isPumpingWhileHeld = false;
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

const char* getPumpingStatus() {
  Pump& pump = pumps[state.pumpIndex];

  if (!pump.isEnabled()) {
    return R_PUMPING_OFF_VALUE;
  }

  if (pump.isPumping()) {
    return R_PUMPING_NOW_VALUE;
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
    "%s%u%c",
    unit != R_SECONDS ? R_GREATER_THAN : "",
    time,
    unit);

  return buffer;
}

const char* getPumpingButtonText() {
  return pumps[state.pumpIndex].isPumping() ? R_STOP_PUMPING_BUTTON : R_START_PUMPING_BUTTON;
}

LcdMenuCharmapView menuCharmapView(lcd, MENU_CHARMAP_VIEW_ID, LCD_START_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdTextValueView<8> titleView(lcd, TITLE_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY, getTitle);
LcdFlashTextView pumpingStatusLabelView(lcd, PUMPING_STATUS_LABEL_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdTextValueView<4> pumpingStatusView(lcd, PUMPING_STATUS_VIEW_ID, 9, LCD_AUTO_VERTICALLY, getPumpingStatus, false);
LcdTextValueView<7> pumpingButtonView(lcd, PUMPING_BUTTON_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY, getPumpingButtonText);

void initViews() {
  pumpingStatusLabelView.setText(R_PUMPING_STATUS_LABEL);
}

void onInit(LcdPage& page, ILcdNavigation* navigator) {
  state.pumpIndex = navigator->hasArgument() ? navigator->getArgumentAs<uint8_t>() : 0;
  state.isPumpingWhileHeld = false;
}

void onTick(LcdPage& page, ILcdNavigation* navigator) {
  if (enc.isTurn()) {
    if (page.getSelectedViewId() == titleView.getId() && titleView.isEditing() && PUMP_COUNT > 0) {
      const int8_t step = enc.isRight() ? 1 : -1;
      state.pumpIndex = stepValue<uint8_t>(state.pumpIndex, 0, PUMP_COUNT - 1, step);
    } else if (!enc.isHold()) {
      enc.isRight() ? page.nextView() : page.prevView();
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
      case PUMPING_BUTTON_VIEW_ID:
        Pump& pump = pumps[state.pumpIndex];
        pump.isPumping() ? pump.stopPumping() : pump.startPumping();
        break;
    }
  }

  if (enc.isHeld()) {
    switch (page.getSelectedViewId()) {
      case TITLE_VIEW_ID:
        navigator->navigateTo(PUMP_SETTINGS_PAGE_ID, ILcdNavigation::asArgument(state.pumpIndex));
        break;
      case PUMPING_BUTTON_VIEW_ID:
        pumpingButtonView.beginEditing();
        pumps[state.pumpIndex].startPumping();
        state.isPumpingWhileHeld = true;
        break;
    }
  }

  if (enc.isRelease()) {
    switch (page.getSelectedViewId()) {
      case PUMPING_BUTTON_VIEW_ID:
        if (state.isPumpingWhileHeld) {
          pumpingButtonView.endEditing();
          pumps[state.pumpIndex].stopPumping();
          state.isPumpingWhileHeld = false;
        }
        break;
    }
  }
}

void onClose(LcdPage& page, ILcdNavigation* navigator) {
  for (uint8_t i = 0; i < PUMP_COUNT; i++) {
    Pump& pump = pumps[i];
    if (pump.isPumping()) {
      pump.stopPumping();
    }
  }
}

LcdView* row0[] = {&menuCharmapView, &titleView};
LcdView* row1[] = {&pumpingStatusLabelView, &pumpingStatusView};
LcdView* row2[] = {&pumpingButtonView};
LcdPageRow rows[] = {
  LcdPageRow(row0),
  LcdPageRow(row1),
  LcdPageRow(row2),
};
LcdPageLayout layout(rows);
LcdPage page(lcd, PUMP_PAGE_ID, layout, onInit, onTick, onClose);
} // namespace PumpPage