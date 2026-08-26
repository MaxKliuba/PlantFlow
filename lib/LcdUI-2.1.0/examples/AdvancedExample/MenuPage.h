namespace MenuPage {
const byte BACK_CHARMAP_VIEW_ID = 0;
const byte TITLE_VIEW_ID = 1;
const byte SET_VALUES_MENU_ITEM_VIEW_ID = 2;
const byte PROGRESSBAR_MENU_ITEM_VIEW_ID = 3;
const byte GRAPH_MENU_ITEM_VIEW_ID = 4;
const byte CUSTOM_VIEW_MENU_ITEM_VIEW_ID = 5;
const byte RESET_VALUES_MENU_ITEM_VIEW_ID = 6;

LcdBackCharmapView backCharmapView(lcd, BACK_CHARMAP_VIEW_ID, LCD_START_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdFlashTextView titleView(lcd, TITLE_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY, false);
LcdFlashTextView setValuesMenuItemView(lcd, SET_VALUES_MENU_ITEM_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdFlashTextView progressBarMenuItemView(lcd, PROGRESSBAR_MENU_ITEM_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdFlashTextView graphMenuItemView(lcd, GRAPH_MENU_ITEM_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdFlashTextView customViewMenuItemView(lcd, CUSTOM_VIEW_MENU_ITEM_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdFlashTextView resetValuesMenuItemView(lcd, RESET_VALUES_MENU_ITEM_VIEW_ID, 1, LCD_AUTO_VERTICALLY);

void initViews() {
  titleView.setText(F("|MENU|"));
  setValuesMenuItemView.setText(F("Set values"));
  progressBarMenuItemView.setText(F("Progress bar"));
  graphMenuItemView.setText(F("Graph"));
  customViewMenuItemView.setText(F("Custom view"));
  resetValuesMenuItemView.setText(F("Reset values"));
}

void onTick(LcdPage& page, LcdNavigator* navigator) {
  if (enc.isTurn()) {
    if (enc.isRight()) {
      page.selectNextView();
    } else {
      page.selectPreviousView();
    }
  }

  if (enc.hasClicks(1)) {
    switch (page.getSelectedViewId()) {
      case BACK_CHARMAP_VIEW_ID:
        navigator->navigateBack(false);
        // navigator->navigateBack(&state.values);
        break;
      case SET_VALUES_MENU_ITEM_VIEW_ID:
        navigator->navigateTo(SET_VALUES_PAGE_ID);
        break;
      case PROGRESSBAR_MENU_ITEM_VIEW_ID:
        navigator->navigateTo(PROGRESSBAR_PAGE_ID);
        break;
      case GRAPH_MENU_ITEM_VIEW_ID:
        navigator->navigateTo(GRAPH_PAGE_ID);
        break;
      case CUSTOM_VIEW_MENU_ITEM_VIEW_ID:
        navigator->navigateTo(CUSTOM_VIEW_PAGE_ID);
        break;
      case RESET_VALUES_MENU_ITEM_VIEW_ID:
        navigator->navigateTo(RESET_VALUES_PAGE_ID);
        break;
    }
  }
}

LcdView* row0[] = { &backCharmapView, &titleView };
LcdView* row1[] = { &setValuesMenuItemView };
LcdView* row2[] = { &progressBarMenuItemView };
LcdView* row3[] = { &graphMenuItemView };
LcdView* row4[] = { &customViewMenuItemView };
LcdView* row5[] = { &resetValuesMenuItemView };
LcdPageRow rows[] = {
  LcdPageRow(row0),
  LcdPageRow(row1),
  LcdPageRow(row2),
  LcdPageRow(row3),
  LcdPageRow(row4),
  LcdPageRow(row5),
};
LcdPageLayout layout(rows);
LcdPage page(lcd, MENU_PAGE_ID, layout, nullptr, onTick);
}
