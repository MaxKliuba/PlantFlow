namespace DetailsPage {
const byte TITLE_VIEW_ID = 1;
const byte INFO_VIEW_ID = 2;
const byte VERSION_VIEW_ID = 3;

LcdFlashTextView titleView(lcd, TITLE_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdFlashTextView infoView(lcd, INFO_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdFlashTextView versionView(lcd, VERSION_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY);

void initViews() {
  titleView.setText(F("<DETAILS|"));
  infoView.setText(F("by MaxClub"));
  versionView.setText(VERSION);
}

void onProcess(LcdPage& page, ILcdNavigation* navigator) {
  if (state.editTitleOnPageInit) {
    state.editTitleOnPageInit = false;
    page.selectViewById(titleView.getId());
    titleView.beginEditing();
  }

  if (enc.isTurn()) {
    if (page.getSelectedViewId() == titleView.getId() && titleView.isEditing()) {
      if (enc.isLeft()) {
        state.editTitleOnPageInit = true;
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
      case TITLE_VIEW_ID:
        !titleView.isEditing() ? titleView.beginEditing() : titleView.endEditing();
        break;
    }
  }
}

LcdView* row0[] = { &titleView };
LcdView* row1[] = { &infoView };
LcdView* row2[] = { &versionView };
LcdPageRow rows[] = {
  LcdPageRow(row0),
  LcdPageRow(row1),
  LcdPageRow(row2),
};
LcdPageLayout layout(rows);
LcdPage page(lcd, DETAILS_PAGE_ID, layout, onProcess);
}
