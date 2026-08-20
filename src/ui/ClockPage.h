#pragma once

#include <Arduino.h>
#include <LcdUI.h>
#include <LcdI2C.h>
#include <RTClib.h>
#include "PageId.h"
#include "BigFont.h"
#include "StringRes.h"

extern LcdI2C lcd;
extern RTC_Millis rtc; // TODO: extern RTC_DS3231 rtc;

namespace ClockPage {
enum ViewId : uint8_t {
  HOUR_VIEW_ID,
  INDICATOR_VIEW_ID,
  MINUTE_VIEW_ID,
  SECOND_VIEW_ID,
};

constexpr uint8_t INDICATOR_BLINK_DURATION_MS = 100;

struct {
  uint8_t hour;
  uint8_t minute;
  uint8_t second;
  uint32_t indicatorBlinkStartedAt = 0;
} state;

uint8_t getTens(uint8_t value) {
  return value / 10;
}

uint8_t getUnits(uint8_t value) {
  return value % 10;
}

void onDrawHour(ILcd& lcd, LcdView& view) {
  BigFont::print(lcd, static_cast<BigFont::Char>(getTens(state.hour)), view.getXPosition(), view.getYPosition());
  BigFont::print(lcd, static_cast<BigFont::Char>(getUnits(state.hour)), view.getXPosition() + BigFont::WIDTH, view.getYPosition());
}

void onClearHour(ILcd& lcd, LcdView& view) {
  BigFont::print(lcd, BigFont::Char::__, view.getXPosition(), view.getYPosition());
  BigFont::print(lcd, BigFont::Char::__, view.getXPosition() + BigFont::WIDTH, view.getYPosition());
}

void onDrawIndicator(ILcd& lcd, LcdView& view) {
  for (uint8_t i = 0; i < BigFont::HEIGHT; i++) {
    lcd.setCursor(view.getXPosition(), view.getYPosition() + i);
    lcd.print(R_TIME_INDICATOR);
  }
}

void onClearIndicator(ILcd& lcd, LcdView& view) {
  for (uint8_t i = 0; i < BigFont::HEIGHT; i++) {
    lcd.setCursor(view.getXPosition(), view.getYPosition() + i);
    lcd.write(_BLANK_CHAR);
  }
}

void onDrawMinute(ILcd& lcd, LcdView& view) {
  BigFont::print(lcd, static_cast<BigFont::Char>(getTens(state.minute)), view.getXPosition(), view.getYPosition());
  BigFont::print(lcd, static_cast<BigFont::Char>(getUnits(state.minute)), view.getXPosition() + BigFont::WIDTH, view.getYPosition());
}

void onClearMinute(ILcd& lcd, LcdView& view) {
  BigFont::print(lcd, BigFont::Char::__, view.getXPosition(), view.getYPosition());
  BigFont::print(lcd, BigFont::Char::__, view.getXPosition() + BigFont::WIDTH, view.getYPosition());
}

const char* getSecond() {
  static char buffer[3];
  snprintf(buffer, sizeof(buffer), "%02u", state.second);
  return buffer;
}

LcdCustomView hourView(lcd, HOUR_VIEW_ID, 0, LCD_AUTO_VERTICALLY, onDrawHour, onClearHour, false);
LcdCustomView indicatorView(lcd, INDICATOR_VIEW_ID, 6, LCD_AUTO_VERTICALLY, onDrawIndicator, onClearIndicator, false);
LcdCustomView minuteView(lcd, MINUTE_VIEW_ID, 7, LCD_AUTO_VERTICALLY, onDrawMinute, onClearMinute, false);
LcdTextValueView<2> secondView(lcd, SECOND_VIEW_ID, 13, LCD_AUTO_VERTICALLY, getSecond, false);

void onInit(LcdPage& page, LcdNavigator* navigator) {
  const DateTime now = rtc.now();

  state.hour = now.hour();
  state.minute = now.minute();
  state.second = now.second();
}

void onTick(LcdPage& page, LcdNavigator* navigator) {
  const uint32_t nowMillis = millis();
  const DateTime now = rtc.now();
  const uint8_t hour = now.hour();
  const uint8_t minute = now.minute();
  const uint8_t second = now.second();

  if (state.hour != hour) {
    state.hour = hour;
    hourView.notifyDataChanged();
  }

  if (state.minute != minute) {
    state.minute = minute;
    minuteView.notifyDataChanged();
  }

  if (state.second != second) {
    state.second = second;
    state.indicatorBlinkStartedAt = nowMillis;
    indicatorView.setVisible(false);
  }

  if (nowMillis - state.indicatorBlinkStartedAt >= INDICATOR_BLINK_DURATION_MS && !indicatorView.isVisible()) {
    indicatorView.setVisible(true);
  }
}

LcdView* row0[] = {&hourView, &indicatorView, &minuteView};
LcdView* row1[] = {&secondView};
LcdPageRow rows[] = {
  LcdPageRow(row0),
  LcdPageRow(row1),
};
LcdPageLayout layout(rows);
LcdPage page(lcd, CLOCK_PAGE_ID, layout, onInit, onTick, nullptr, false);
} // namespace ClockPage