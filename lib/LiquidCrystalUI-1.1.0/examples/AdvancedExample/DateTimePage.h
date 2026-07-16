namespace DateTimePage {
const byte TITLE_VIEW_ID = 1;
const byte TIME_VALUE_VIEW_ID = 2;
const byte DATE_VALUE_VIEW_ID = 3;

const char* getTime() {
  return __TIME__;
}

const char* getDate() {
  return __DATE__;
}

LcdFlashTextView titleView(lcd, TITLE_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdTextValueView<8> timeValueView(lcd, TIME_VALUE_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY, getTime);
LcdTextValueView<11> dateValueView(lcd, DATE_VALUE_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY, getDate);

void initViews() {
  titleView.setText(F("<DATE&TIME>"));
}

void onProcess(LcdPage& page, ILcdNavigation* navigator) {
  if (state.editTitleOnPageInit) {
    state.editTitleOnPageInit = false;
    page.selectViewById(titleView.getId());
    titleView.beginEditing();
  }

  if (enc.isTurn()) {
    if (page.getSelectedViewId() == titleView.getId() && titleView.isEditing()) {
      state.editTitleOnPageInit = true;
      navigator->navigateTo(enc.isRight() ? DETAILS_PAGE_ID : MAIN_PAGE_ID);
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
      case TITLE_VIEW_ID:
        !titleView.isEditing() ? titleView.beginEditing() : titleView.endEditing();
        break;
    }
  }
}

LcdView* row0[] = { &titleView };
LcdView* row1[] = { &timeValueView };
LcdView* row2[] = { &dateValueView };
LcdPageRow rows[] = {
  LcdPageRow(row0),
  LcdPageRow(row1),
  LcdPageRow(row2),
};
LcdPageLayout layout(rows);
LcdPage page(lcd, DATETIME_PAGE_ID, layout, onProcess);
}
