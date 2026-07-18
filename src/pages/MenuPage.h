#include <Arduino.h>
#include <LcdUI.h>
#include <EncButton2.h>
#include "PageId.h"

extern LcdI2C lcd;
extern EncButton2<EB_ENCBTN> enc;

namespace MenuPage {
enum ViewId : uint8_t {
  BACK_CHARMAP_VIEW_ID,
  TITLE_VIEW_ID,
  PUMP_CONFIG_MENU_ITEM_VIEW_ID,
  TANK_CONFIG_MENU_ITEM_VIEW_ID,
  INFO_MENU_ITEM_VIEW_ID
};

LcdBackCharmapView backCharmapView(lcd, BACK_CHARMAP_VIEW_ID, LCD_START_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdFlashTextView titleView(lcd, TITLE_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY, false);
LcdFlashTextView pumpConfigMenuItemView(lcd, PUMP_CONFIG_MENU_ITEM_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdFlashTextView tankConfigMenuItemView(lcd, TANK_CONFIG_MENU_ITEM_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdFlashTextView infoMenuItemView(lcd, INFO_MENU_ITEM_VIEW_ID, 1, LCD_AUTO_VERTICALLY);

void initViews() {
  titleView.setText(F("|MENU|"));
  pumpConfigMenuItemView.setText(F("Pump config"));
  tankConfigMenuItemView.setText(F("Tank config"));
  infoMenuItemView.setText(F("Info"));
}

void onTick(LcdPage& page, ILcdNavigation* navigator) {
  if (enc.isTurn()) {
    if (enc.isRight()) {
      page.nextView();
    } else {
      page.prevView();
    }
  }

  if (enc.hasClicks(1)) {
    switch (page.getSelectedViewId()) {
      case BACK_CHARMAP_VIEW_ID:
        navigator->navigateBack();
        break;
      case PUMP_CONFIG_MENU_ITEM_VIEW_ID:
        navigator->navigateTo(PUMP_CONFIG_PAGE_ID);
        break;
      case TANK_CONFIG_MENU_ITEM_VIEW_ID:
        navigator->navigateTo(TANK_CONFIG_PAGE_ID);
        break;
      case INFO_MENU_ITEM_VIEW_ID:
        navigator->navigateTo(INFO_PAGE_ID);
        break;
    }
  }
}

LcdView* row0[] = {&backCharmapView, &titleView};
LcdView* row1[] = {&pumpConfigMenuItemView};
LcdView* row2[] = {&tankConfigMenuItemView};
LcdView* row3[] = {&infoMenuItemView};
LcdPageRow rows[] = {
  LcdPageRow(row0),
  LcdPageRow(row1),
  LcdPageRow(row2),
  LcdPageRow(row3),
};
LcdPageLayout layout(rows);
LcdPage page(lcd, MENU_PAGE_ID, layout, nullptr, onTick);
} // namespace MenuPage