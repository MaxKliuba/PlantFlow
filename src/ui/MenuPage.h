#pragma once

#include <Arduino.h>
#include <LcdUI.h>
#include <LcdI2C.h>
#include <EncButton2.h>
#include "PageId.h"
#include "StringRes.h"

extern LcdI2C lcd;
extern EncButton2<EB_ENCBTN> enc;

namespace MenuPage {
enum ViewId : uint8_t {
  BACK_CHARMAP_VIEW_ID,
  TITLE_VIEW_ID,
  PUMP_SETTINGS_MENU_ITEM_VIEW_ID,
  TANK_SETTINGS_MENU_ITEM_VIEW_ID,
  DATE_TIME_SETTINGS_MENU_ITEM_VIEW_ID,
  INFO_MENU_ITEM_VIEW_ID,
  FACTORY_RESET_MENU_ITEM_ID,
};

LcdBackCharmapView backCharmapView(lcd, BACK_CHARMAP_VIEW_ID, LCD_START_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdFlashTextView titleView(lcd, TITLE_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY, false);
LcdFlashTextView pumpSettingsMenuItemView(lcd, PUMP_SETTINGS_MENU_ITEM_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdFlashTextView tankSettingsMenuItemView(lcd, TANK_SETTINGS_MENU_ITEM_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdFlashTextView dateTimeSettingsMenuItemView(lcd, DATE_TIME_SETTINGS_MENU_ITEM_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdFlashTextView infoMenuItemView(lcd, INFO_MENU_ITEM_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdFlashTextView factoryResetMenuItemView(lcd, FACTORY_RESET_MENU_ITEM_ID, 1, LCD_AUTO_VERTICALLY);

void initViews() {
  titleView.setText(R_MENU_TITLE);
  pumpSettingsMenuItemView.setText(R_PUMPING_SETTINGS_MENU_ITEM);
  tankSettingsMenuItemView.setText(R_TANK_SETTINGS_MENU_ITEM);
  dateTimeSettingsMenuItemView.setText(R_DATE_TIME_SETTINGS_MENU_ITEM);
  infoMenuItemView.setText(R_INFO_MENU_ITEM);
  factoryResetMenuItemView.setText(R_FACTORY_RESET_MENU_ITEM);
}

void onTick(LcdPage& page, LcdNavigator* navigator) {
  if (enc.isTurn()) {
    enc.isRight() ? page.nextView() : page.prevView();
  }

  if (enc.hasClicks(1)) {
    switch (page.getSelectedViewId()) {
      case BACK_CHARMAP_VIEW_ID:
        navigator->navigateBack();
        break;
      case PUMP_SETTINGS_MENU_ITEM_VIEW_ID:
        navigator->navigateTo(PUMP_SETTINGS_PAGE_ID);
        break;
      case TANK_SETTINGS_MENU_ITEM_VIEW_ID:
        navigator->navigateTo(TANK_SETTINGS_PAGE_ID);
        break;
      case DATE_TIME_SETTINGS_MENU_ITEM_VIEW_ID:
        navigator->navigateTo(DATE_TIME_SETTINGS_PAGE_ID);
        break;
      case INFO_MENU_ITEM_VIEW_ID:
        navigator->navigateTo(INFO_PAGE_ID);
        break;
      case FACTORY_RESET_MENU_ITEM_ID:
        navigator->navigateTo(FACTORY_RESET_PAGE_ID);
        break;
    }
  }
}

LcdView* row0[] = {&backCharmapView, &titleView};
LcdView* row1[] = {&pumpSettingsMenuItemView};
LcdView* row2[] = {&tankSettingsMenuItemView};
LcdView* row3[] = {&dateTimeSettingsMenuItemView};
LcdView* row4[] = {&infoMenuItemView};
LcdView* row5[] = {&factoryResetMenuItemView};
LcdPageRow rows[] = {
  LcdPageRow(row0),
  LcdPageRow(row1),
  LcdPageRow(row2),
  LcdPageRow(row3),
  LcdPageRow(row4),
  LcdPageRow(row5),
};
LcdPageLayout layout(rows);
LcdPage page(lcd, MENU_PAGE_ID, layout, nullptr, onTick);
} // namespace MenuPage