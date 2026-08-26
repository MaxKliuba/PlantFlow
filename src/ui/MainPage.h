#pragma once

#include <Arduino.h>
#include <LcdUI.h>
#include <LcdI2C.h>
#include <EncButton2.h>
#include "PageId.h"
#include "StringRes.h"
#include "Utils.h"
#include "domain/PumpingScheduler.h"

extern LcdI2C lcd;
extern EncButton2<EB_ENCBTN> enc;
extern PumpingScheduler pumpingSchedulers[];

namespace MainPage {
enum ViewId : uint8_t {
  MENU_CHARMAP_VIEW_ID,
  TITLE_VIEW_ID,
  PUMPING_STATUS_LABEL_VIEW_ID,
  PUMPING_STATUS_VIEW_ID,
  PUMPING_BUTTON_VIEW_ID,
};

constexpr uint32_t _SECONDS_PER_MINUTE = 60UL;
constexpr uint32_t _SECONDS_PER_HOUR = 60UL * _SECONDS_PER_MINUTE;
constexpr uint32_t _SECONDS_PER_DAY = 24UL * _SECONDS_PER_HOUR;

struct {
  uint8_t channelIndex = 0;
  bool isPumpingWhileHeld = false;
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

const char* getPumpingStatus() {
  PumpingScheduler& scheduler = pumpingSchedulers[state.channelIndex];

  if (scheduler.isPumping()) {
    return R_PUMPING_NOW_VALUE;
  }

  if (!scheduler.isEnabled()) {
    return R_PUMPING_OFF_VALUE;
  }

  const uint32_t timestampSec = scheduler.calculateSecondsUntilNextPumping();
  const uint8_t days = timestampSec / _SECONDS_PER_DAY;
  const uint8_t hours = (timestampSec % _SECONDS_PER_DAY) / _SECONDS_PER_HOUR;
  const uint8_t minutes = (timestampSec % _SECONDS_PER_HOUR) / _SECONDS_PER_MINUTE;
  const uint8_t seconds = timestampSec % _SECONDS_PER_MINUTE;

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
  return pumpingSchedulers[state.channelIndex].isPumping() ? R_STOP_PUMPING_BUTTON : R_START_PUMPING_BUTTON;
}

LcdMenuCharmapView menuCharmapView(lcd, MENU_CHARMAP_VIEW_ID, LCD_START_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdTextValueView<6> titleView(lcd, TITLE_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY, getTitle);
LcdFlashTextView pumpingStatusLabelView(lcd, PUMPING_STATUS_LABEL_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdTextValueView<4> pumpingStatusView(lcd, PUMPING_STATUS_VIEW_ID, 7, LCD_AUTO_VERTICALLY, getPumpingStatus, false);
LcdTextValueView<7> pumpingButtonView(lcd, PUMPING_BUTTON_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY, getPumpingButtonText);

void initViews() {
  pumpingStatusLabelView.setText(R_PUMPING_STATUS_LABEL);
}

void onInit(LcdPage& page, LcdNavigator* navigator) {
  state.channelIndex = navigator->hasArgument() ? navigator->getArgumentAs<uint8_t>() : state.channelIndex;
  state.isPumpingWhileHeld = false;
}

void onTick(LcdPage& page, LcdNavigator* navigator) {
  if (enc.isTurn()) {
    const bool isRight = enc.isRight();

    if (page.getSelectedViewId() == titleView.getId() && titleView.isEditing() && CHANNEL_COUNT > 0) {
      const int8_t step = isRight ? 1 : -1;
      state.channelIndex = stepValue<uint8_t>(state.channelIndex, 0, CHANNEL_COUNT - 1, step);
    } else if (!enc.isHold()) {
      isRight ? page.selectNextView() : page.selectPreviousView();
    }
  }

  if (enc.hasClicks(1)) {
    switch (page.getSelectedViewId()) {
      case MENU_CHARMAP_VIEW_ID:
        navigator->navigateTo(MENU_PAGE_ID);
        break;
      case TITLE_VIEW_ID:
        if (CHANNEL_COUNT > 1) {
          !titleView.isEditing() ? titleView.beginEditing() : titleView.endEditing();
        }
        break;
      case PUMPING_BUTTON_VIEW_ID:
        PumpingScheduler& scheduler = pumpingSchedulers[state.channelIndex];
        if (scheduler.isEnabled()) {
          scheduler.isPumping() ? scheduler.stopPumping() : scheduler.startPumping();
        }
        break;
    }
  }

  if (enc.isHeld()) {
    switch (page.getSelectedViewId()) {
      case TITLE_VIEW_ID:
        navigator->navigateTo(PUMPING_SETTINGS_PAGE_ID, state.channelIndex);
        break;
      case PUMPING_BUTTON_VIEW_ID:
        pumpingButtonView.beginEditing();
        pumpingSchedulers[state.channelIndex].startPumping();
        state.isPumpingWhileHeld = true;
        break;
    }
  }

  if (enc.isRelease()) {
    switch (page.getSelectedViewId()) {
      case PUMPING_BUTTON_VIEW_ID:
        if (state.isPumpingWhileHeld) {
          pumpingButtonView.endEditing();
          pumpingSchedulers[state.channelIndex].stopPumping();
          state.isPumpingWhileHeld = false;
        }
        break;
    }
  }
}

void onClose(LcdPage& page, LcdNavigator* navigator) {
  for (uint8_t i = 0; i < CHANNEL_COUNT; i++) {
    PumpingScheduler& scheduler = pumpingSchedulers[i];
    if (scheduler.isPumping()) {
      scheduler.stopPumping();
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
LcdPage page(lcd, MAIN_PAGE_ID, layout, onInit, onTick, onClose);
} // namespace MainPage