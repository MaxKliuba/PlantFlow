namespace ResetValuesPage {
const byte BACK_CHARMAP_VIEW_ID = 0;
const byte TITLE_VIEW_ID = 1;
const byte OK_VIEW_ID = 2;

LcdBackCharmapView backCharmapView(lcd, BACK_CHARMAP_VIEW_ID, LCD_START_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdFlashTextView titleView(lcd, TITLE_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY, false);
LcdFlashTextView okView(lcd, OK_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY);

void initViews() {
  titleView.setText(F("RESET?"));
  okView.setText(F("[OK]"));
}

void onProcess(LcdPage& page, ILcdNavigation* navigator) {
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
        navigator->navigateTo(MENU_PAGE_ID);
        break;
      case OK_VIEW_ID:
        state.values = Values();
        navigator->navigateTo(MENU_PAGE_ID);
        break;
    }
  }
}

LcdView* row0[] = { &backCharmapView, &titleView };
LcdView* row1[] = { &okView };
LcdPageRow rows[] = {
  LcdPageRow(row0),
  LcdPageRow(row1),
};
LcdPageLayout layout(rows);
LcdPage page(lcd, RESET_VALUES_PAGE_ID, layout, onProcess);
}
