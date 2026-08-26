namespace ProgressBarPage {
const byte BACK_CHARMAP_VIEW_ID = 0;
const byte TITLE_VIEW_ID = 1;
const byte PROGRESSBAR_VIEW_ID = 2;
const byte PROGRESSBAR_VALUE_VIEW_ID = 3;

byte getProgressBarValue() {
  return state.values.progressBarValue;
}

const char* getProgressBarTextValue() {
  static char buffer[4];
  snprintf(buffer, sizeof(buffer), "%u", state.values.progressBarValue);
  return buffer;
}

LcdBackCharmapView backCharmapView(lcd, BACK_CHARMAP_VIEW_ID, LCD_START_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdFlashTextView titleView(lcd, TITLE_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY, false);
LcdProgressBarView progressBarView(lcd, PROGRESSBAR_VIEW_ID, 1, LCD_AUTO_VERTICALLY, 11, getProgressBarValue, 0, 255);
LcdTextValueView<3> progressBarValueView(lcd, PROGRESSBAR_VALUE_VIEW_ID, 13, LCD_AUTO_VERTICALLY, getProgressBarTextValue, false);

void initViews() {
  titleView.setText(F("|PROGRESS BAR|"));
}

void onTick(LcdPage& page, LcdNavigator* navigator) {
  if (enc.isTurn()) {
    if (page.getSelectedViewId() == progressBarView.getId() && progressBarView.isEditing()) {
      enc.isRight() ? state.values.progressBarValue++ : state.values.progressBarValue--;
    } else {
      if (enc.isRight()) {
        page.selectNextView();
      } else {
        page.selectPreviousView();
      }
    }
  }

  if (enc.hasClicks(1)) {
    switch (page.getSelectedViewId()) {
      case BACK_CHARMAP_VIEW_ID:
        navigator->navigateBack();
        break;
      case PROGRESSBAR_VIEW_ID:
        !progressBarView.isEditing() ? progressBarView.beginEditing() : progressBarView.endEditing();
        break;
    }
  }
}

LcdView* row0[] = { &backCharmapView, &titleView };
LcdView* row1[] = { &progressBarView, &progressBarValueView };
LcdPageRow rows[] = {
  LcdPageRow(row0),
  LcdPageRow(row1),
};
LcdPageLayout layout(rows);
LcdPage page(lcd, PROGRESSBAR_PAGE_ID, layout, nullptr, onTick, nullptr, false);
}
