namespace MainPage {
const byte MENU_CHARMAP_VIEW_ID = 0;
const byte TITLE_VIEW_ID = 1;
const byte HELLO_VIEW_ID = 2;

LcdMenuCharmapView menuCharmapView(lcd, MENU_CHARMAP_VIEW_ID, LCD_START_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdFlashTextView titleView(lcd, TITLE_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdScrollableTextView helloView(lcd, HELLO_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY, 6, "Hello World", true);

void initViews() {
  titleView.setText(F("|MAIN>"));
}

void onInit(LcdPage& page, ILcdNavigation* navigator) {
  const bool editTitle = navigator->hasArgument() ? navigator->getArgumentAs<bool>() : true;
  // Values* values = navigator->hasArgument() ? navigator->getArgumentAsPtrTo<Values>() : nullptr;

  if (editTitle) {
    page.selectViewById(titleView.getId());
    titleView.beginEditing();
  }
}

void onTick(LcdPage& page, ILcdNavigation* navigator) {
  if (enc.isTurn()) {
    if (page.getSelectedViewId() == titleView.getId() && titleView.isEditing()) {
      if (enc.isRight()) {
        navigator->navigateTo(DATETIME_PAGE_ID);
      }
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
    }
  }
}

void onClose(LcdPage& page, ILcdNavigation* navigator) {
  // EEPROM.put(VALUES_ADDRESS, state.values);
}

LcdView* row0[] = { &menuCharmapView, &titleView };
LcdView* row1[] = { &helloView };
LcdPageRow rows[] = {
  LcdPageRow(row0),
  LcdPageRow(row1),
};
LcdPageLayout layout(rows);
LcdPage page(lcd, MAIN_PAGE_ID, layout, onInit, onTick, onClose);
}
