#include <Arduino.h>
#include <LcdUI.h>
#include <EncButton2.h>
#include "PageId.h"
#include "StringRes.h"

extern LcdI2C lcd;
extern EncButton2<EB_ENCBTN> enc;

namespace MainPage {
enum ViewId : uint8_t {
  MENU_CHARMAP_VIEW_ID,
  TITLE_VIEW_ID,
};

LcdMenuCharmapView menuCharmapView(lcd, MENU_CHARMAP_VIEW_ID, LCD_START_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdFlashTextView titleView(lcd, TITLE_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY, false);

void initViews() {
  titleView.setText(R_MAIN_TITLE);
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
      case MENU_CHARMAP_VIEW_ID:
        navigator->navigateTo(MENU_PAGE_ID);
        break;
    }
  }
}

LcdView* row0[] = {&menuCharmapView, &titleView};
LcdPageRow rows[] = {
  LcdPageRow(row0),
};
LcdPageLayout layout(rows);
LcdPage page(lcd, MAIN_PAGE_ID, layout, nullptr, onTick);
} // namespace MainPage