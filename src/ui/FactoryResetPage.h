#pragma once

#include <LcdUI.h>
#include <LcdI2C.h>
#include <EncButton2.h>
#include "PageId.h"
#include "StringRes.h"
#include "Utils.h"
#include "data/SettingsStorage.h"

extern LcdI2C lcd;
extern EncButton2<EB_ENCBTN> enc;

namespace FactoryResetPage {
enum ViewId : uint8_t {
  TITLE_VIEW_ID,
  NO_BUTTON_VIEW_ID,
  YES_BUTTON_VIEW_ID,
};

LcdFlashTextView titleView(lcd, TITLE_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY, false);
LcdFlashTextView noButtonView(lcd, NO_BUTTON_VIEW_ID, 2, LCD_AUTO_VERTICALLY);
LcdFlashTextView yesButtonView(lcd, YES_BUTTON_VIEW_ID, 9, LCD_AUTO_VERTICALLY);

void initViews() {
  titleView.setText(R_FACTORY_RESET_TITLE);
  noButtonView.setText(R_NO_BUTTON);
  yesButtonView.setText(R_YES_BUTTON);
}

void onTick(LcdPage& page, LcdNavigator* navigator) {
  if (enc.isTurn()) {
    enc.isRight() ? page.selectNextView() : page.selectPreviousView();
  }

  if (enc.hasClicks(1)) {
    switch (page.getSelectedViewId()) {
      case NO_BUTTON_VIEW_ID:
        navigator->navigateBack();
        break;
      case YES_BUTTON_VIEW_ID:
        SettingsStorage::reset();
        reboot();
        break;
    }
  }
}

LcdView* row0[] = {&titleView};
LcdView* row1[] = {&noButtonView, &yesButtonView};
LcdPageRow rows[] = {
  LcdPageRow(row0),
  LcdPageRow(row1),
};
LcdPageLayout layout(rows);
LcdPage page(lcd, FACTORY_RESET_PAGE_ID, layout, nullptr, onTick);
} // namespace FactoryResetPage