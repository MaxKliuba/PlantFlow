#pragma once

#include <Arduino.h>
#include <LcdUI.h>
#include <LcdI2C.h>
#include <RTClib.h>
#include <EncButton2.h>
#include "PageId.h"
#include "StringRes.h"
#include "Utils.h"

extern LcdI2C lcd;
extern RTC_Millis rtc; // TODO: extern RTC_DS3231 rtc;
extern EncButton2<EB_ENCBTN> enc;

namespace DateTimeSettingsPage {
enum ViewId : uint8_t {
  BACK_CHARMAP_VIEW_ID,
  TITLE_VIEW_ID,
  TIME_LABEL_VIEW_ID,
  TIME_DELIMITER_VIEW_ID,
  HOUR_VALUE_VIEW_ID,
  MINUTE_VALUE_VIEW_ID,
  DATE_LABEL_VIEW_ID,
  DATE_DELIMITER_VIEW_ID,
  DAY_VALUE_VIEW_ID,
  MONTH_VALUE_VIEW_ID,
  YEAR_VALUE_VIEW_ID,
};

constexpr uint8_t MIN_HOUR = 0;
constexpr uint8_t MAX_HOUR = 23;
constexpr uint8_t MIN_MINUTE = 0;
constexpr uint8_t MAX_MINUTE = 59;
constexpr uint8_t MIN_DAY = 1;
constexpr uint8_t MAX_DAY = 31;
constexpr uint8_t MIN_MONTH = 1;
constexpr uint8_t MAX_MONTH = 12;
constexpr uint8_t MIN_YEAR = 0;
constexpr uint8_t MAX_YEAR = 99;
constexpr uint16_t YEAR_OFFSET = 2000;
constexpr uint8_t DEFAULT_STEP = 1;

struct {
  uint8_t hour;
  uint8_t minute;
  uint8_t second;
  uint8_t day;
  uint8_t month;
  uint8_t year;
  DateTime initDt;
} state;

const char* getHour() {
  static char buffer[3];
  snprintf(buffer, sizeof(buffer), "%02u", state.hour);
  return buffer;
}

const char* getMinute() {
  static char buffer[3];
  snprintf(buffer, sizeof(buffer), "%02u", state.minute);
  return buffer;
}

const char* getDay() {
  static char buffer[3];
  snprintf(buffer, sizeof(buffer), "%02u", state.day);
  return buffer;
}

const char* getMonth() {
  static char buffer[3];
  snprintf(buffer, sizeof(buffer), "%02u", state.month);
  return buffer;
}

const char* getYear() {
  static char buffer[3];
  snprintf(buffer, sizeof(buffer), "%02u", state.year);
  return buffer;
}

LcdBackCharmapView backCharmapView(lcd, BACK_CHARMAP_VIEW_ID, LCD_START_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdFlashTextView titleView(lcd, TITLE_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY, false);
LcdFlashTextView timeLabelView(lcd, TIME_LABEL_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdFlashTextView timeDelimiterView(lcd, TIME_DELIMITER_VIEW_ID, 6, LCD_AUTO_VERTICALLY, false);
LcdTextValueView<2> hourValueView(lcd, HOUR_VALUE_VIEW_ID, 4, LCD_AUTO_VERTICALLY, getHour, false);
LcdTextValueView<2> minuteValueView(lcd, MINUTE_VALUE_VIEW_ID, 7, LCD_AUTO_VERTICALLY, getMinute, false);
LcdFlashTextView dateLabelView(lcd, DATE_LABEL_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdFlashTextView dateDelimiterView(lcd, DATE_DELIMITER_VIEW_ID, 6, LCD_AUTO_VERTICALLY, false);
LcdTextValueView<2> dayValueView(lcd, DAY_VALUE_VIEW_ID, 4, LCD_AUTO_VERTICALLY, getDay, false);
LcdTextValueView<2> monthValueView(lcd, MONTH_VALUE_VIEW_ID, 7, LCD_AUTO_VERTICALLY, getMonth, false);
LcdTextValueView<2> yearValueView(lcd, YEAR_VALUE_VIEW_ID, 10, LCD_AUTO_VERTICALLY, getYear, false);

void initViews() {
  titleView.setText(R_DATE_TIME_SETTINGS_TITLE);
  timeLabelView.setText(R_TIME_LABEL);
  timeDelimiterView.setText(R_TIME_DELIMITER);
  dateLabelView.setText(R_DATE_LABEL);
  dateDelimiterView.setText(R_DATE_DELIMITER);
}

void onInit(LcdPage& page, LcdNavigator* navigator) {
  const DateTime now = rtc.now();

  state.hour = now.hour();
  state.minute = now.minute();
  state.second = now.second();
  state.day = now.day();
  state.month = now.month();
  state.year = now.year() - YEAR_OFFSET;
  state.initDt = now;
}

void onTick(LcdPage& page, LcdNavigator* navigator) {
  if (enc.isTurn()) {
    const bool isRight = enc.isRight();
    const int8_t step = DEFAULT_STEP * (isRight ? 1 : -1);

    if (page.getSelectedViewId() == hourValueView.getId() && hourValueView.isEditing()) {
      state.hour = stepValue<uint8_t>(state.hour, MIN_HOUR, MAX_HOUR, step);
    } else if (page.getSelectedViewId() == minuteValueView.getId() && minuteValueView.isEditing()) {
      state.minute = stepValue<uint8_t>(state.minute, MIN_MINUTE, MAX_MINUTE, step);
    } else if (page.getSelectedViewId() == dayValueView.getId() && dayValueView.isEditing()) {
      state.day = stepValue<uint8_t>(state.day, MIN_DAY, MAX_DAY, step);
    } else if (page.getSelectedViewId() == monthValueView.getId() && monthValueView.isEditing()) {
      state.month = stepValue<uint8_t>(state.month, MIN_MONTH, MAX_MONTH, step);
    } else if (page.getSelectedViewId() == yearValueView.getId() && yearValueView.isEditing()) {
      state.year = stepValue<uint8_t>(state.year, MIN_YEAR, MAX_YEAR, step);
    } else {
      isRight ? page.selectNextView() : page.selectPreviousView();
    }
  }

  if (enc.hasClicks(1)) {
    switch (page.getSelectedViewId()) {
      case BACK_CHARMAP_VIEW_ID:
        navigator->navigateBack();
        break;
      case TIME_LABEL_VIEW_ID:
        hourValueView.setEnabled(true);
        minuteValueView.setEnabled(true);
        page.selectViewById(hourValueView.getId());
        hourValueView.beginEditing();
        break;
      case HOUR_VALUE_VIEW_ID:
        hourValueView.endEditing();
        page.selectViewById(minuteValueView.getId());
        minuteValueView.beginEditing();
        break;
      case MINUTE_VALUE_VIEW_ID:
        minuteValueView.endEditing();
        page.selectViewById(timeLabelView.getId());
        hourValueView.setEnabled(false);
        minuteValueView.setEnabled(false);
        timeDelimiterView.notifyDataChanged();
        break;
      case DATE_LABEL_VIEW_ID:
        dayValueView.setEnabled(true);
        monthValueView.setEnabled(true);
        yearValueView.setEnabled(true);
        page.selectViewById(dayValueView.getId());
        dayValueView.beginEditing();
        break;
      case DAY_VALUE_VIEW_ID:
        dayValueView.endEditing();
        page.selectViewById(monthValueView.getId());
        monthValueView.beginEditing();
        break;
      case MONTH_VALUE_VIEW_ID:
        monthValueView.endEditing();
        page.selectViewById(yearValueView.getId());
        yearValueView.beginEditing();
        break;
      case YEAR_VALUE_VIEW_ID:
        yearValueView.endEditing();
        page.selectViewById(dateLabelView.getId());
        dayValueView.setEnabled(false);
        monthValueView.setEnabled(false);
        yearValueView.setEnabled(false);
        dateDelimiterView.notifyDataChanged();
        break;
    }
  }
}

void onClose(LcdPage& page, LcdNavigator* navigator) {
  const DateTime dt = DateTime(
    state.year + YEAR_OFFSET,
    state.month,
    state.day,
    state.hour,
    state.minute,
    state.second);

  if (dt != state.initDt) {
    rtc.adjust(dt);
  }
}

LcdView* row0[] = {&backCharmapView, &titleView};
LcdView* row1[] = {
  &timeLabelView,
  &timeDelimiterView,
  &hourValueView,
  &minuteValueView,
};
LcdView* row2[] = {
  &dateLabelView,
  &dateDelimiterView,
  &dayValueView,
  &monthValueView,
  &yearValueView,
};
LcdPageRow rows[] = {
  LcdPageRow(row0),
  LcdPageRow(row1),
  LcdPageRow(row2),
};
LcdPageLayout layout(rows);
LcdPage page(lcd, DATE_TIME_SETTINGS_PAGE_ID, layout, onInit, onTick, onClose);
} // namespace DateTimeSettingsPage