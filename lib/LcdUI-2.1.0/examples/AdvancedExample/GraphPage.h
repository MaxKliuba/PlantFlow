namespace GraphPage {
const byte BACK_CHARMAP_VIEW_ID = 0;
const byte TITLE_VIEW_ID = 1;
const byte GRAPH_REFRESH_VIEW_ID = 2;
const byte GRAPH_VIEW_ID = 3;

LcdBackCharmapView backCharmapView(lcd, BACK_CHARMAP_VIEW_ID, LCD_START_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdFlashTextView titleView(lcd, TITLE_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY, false);
LcdCharView graphRefreshView(lcd, GRAPH_REFRESH_VIEW_ID, LCD_END_HORIZONTALLY, LCD_AUTO_VERTICALLY, '*');
LcdGraphView graphView(lcd, GRAPH_VIEW_ID, 0, LCD_AUTO_VERTICALLY, 16, 1, state.values.graphValues, 1, 16, false);

void initViews() {
  titleView.setText(F("|GRAPH|"));
}

void shiftArrayLeft(byte arr[], byte length) {
  byte firstByte = arr[0];
  for (int i = 0; i < length - 1; i++) {
    arr[i] = arr[i + 1];
  }
  arr[length - 1] = firstByte;
}

void shiftArrayRight(byte arr[], byte length) {
  byte lastByte = arr[length - 1];
  for (int i = length - 1; i > 0; i--) {
    arr[i] = arr[i - 1];
  }
  arr[0] = lastByte;
}

void onTick(LcdPage& page, LcdNavigator* navigator) {
  if (enc.isTurn()) {
    if (page.getSelectedViewId() == graphRefreshView.getId() && graphRefreshView.isEditing()) {
      byte length = sizeof(state.values.graphValues);
      enc.isRight() ? shiftArrayRight(state.values.graphValues, length) : shiftArrayLeft(state.values.graphValues, length);
      graphView.notifyDataChanged();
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
      case GRAPH_REFRESH_VIEW_ID:
        !graphRefreshView.isEditing() ? graphRefreshView.beginEditing() : graphRefreshView.endEditing();
        break;
    }
  }
}

LcdView* row0[] = { &backCharmapView, &titleView, &graphRefreshView };
LcdView* row1[] = { &graphView };
LcdPageRow rows[] = {
  LcdPageRow(row0),
  LcdPageRow(row1),
};
LcdPageLayout layout(rows);
LcdPage page(lcd, GRAPH_PAGE_ID, layout, nullptr, onTick, nullptr, false);
}
