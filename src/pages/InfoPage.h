#include <Arduino.h>
#include <LcdUI.h>
#include <EncButton2.h>
#include "PageId.h"
#include "StringRes.h"

extern LcdI2C lcd;
extern EncButton2<EB_ENCBTN> enc;

namespace InfoPage {
enum ViewId : uint8_t {
  BACK_CHARMAP_VIEW_ID,
  TITLE_VIEW_ID,
  NAME_VIEW_ID,
  VERSION_VIEW_ID,
  AUTHOR_VIEW_ID,
};

LcdBackCharmapView backCharmapView(lcd, BACK_CHARMAP_VIEW_ID, LCD_START_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdFlashTextView titleView(lcd, TITLE_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY, false);
LcdFlashTextView nameView(lcd, NAME_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdFlashTextView versionView(lcd, VERSION_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdFlashTextView authorView(lcd, AUTHOR_VIEW_ID, 1, LCD_AUTO_VERTICALLY);

void initViews() {
  titleView.setText(R_INFO_TITLE);
  nameView.setText(F(APP_NAME));
  versionView.setText(F(APP_VERSION));
  authorView.setText(F(APP_AUTHOR));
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
    }
  }
}

LcdView* row0[] = {&backCharmapView, &titleView};
LcdView* row1[] = {&nameView};
LcdView* row2[] = {&versionView};
LcdView* row3[] = {&authorView};
LcdPageRow rows[] = {
  LcdPageRow(row0),
  LcdPageRow(row1),
  LcdPageRow(row2),
  LcdPageRow(row3),
};
LcdPageLayout layout(rows);
LcdPage page(lcd, INFO_PAGE_ID, layout, nullptr, onTick);
} // namespace InfoPage