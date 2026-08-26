namespace MenuPage {
const byte BACK_CHARMAP_VIEW_ID = 0;
const byte TITLE_VIEW_ID = 1;
const byte VIEW_1_ID = 2;
const byte VIEW_2_ID = 3;
const byte VIEW_3_ID = 4;
const byte VIEW_4_ID = 5;
const byte VIEW_5_ID = 6;
const byte VIEW_6_ID = 7;
const byte VIEW_7_ID = 8;
const byte VIEW_8_ID = 9;
const byte VIEW_9_ID = 10;
const byte VIEW_10_ID = 11;

LcdBackCharmapView backCharmapView(lcd, BACK_CHARMAP_VIEW_ID, LCD_START_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdFlashTextView menuTitleView(lcd, TITLE_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY, false);
LcdFlashTextView view1(lcd, VIEW_1_ID, 1, LCD_AUTO_VERTICALLY);
LcdFlashTextView view2(lcd, VIEW_2_ID, 1, LCD_AUTO_VERTICALLY);
LcdFlashTextView view3(lcd, VIEW_3_ID, 1, LCD_AUTO_VERTICALLY);
LcdFlashTextView view4(lcd, VIEW_4_ID, 1, LCD_AUTO_VERTICALLY);
LcdFlashTextView view5(lcd, VIEW_5_ID, 1, LCD_AUTO_VERTICALLY);
LcdFlashTextView view6(lcd, VIEW_6_ID, 1, LCD_AUTO_VERTICALLY);
LcdFlashTextView view7(lcd, VIEW_7_ID, 1, LCD_AUTO_VERTICALLY);
LcdFlashTextView view8(lcd, VIEW_8_ID, 1, LCD_AUTO_VERTICALLY);
LcdFlashTextView view9(lcd, VIEW_9_ID, 1, LCD_AUTO_VERTICALLY);
LcdFlashTextView view10(lcd, VIEW_10_ID, 1, LCD_AUTO_VERTICALLY);

void initViews() {
  menuTitleView.setText(F("|MENU|"));
  view1.setText(F("Item 1"));
  view2.setText(F("Item 2"));
  view3.setText(F("Item 3"));
  view4.setText(F("Item 4"));
  view5.setText(F("Item 5"));
  view6.setText(F("Item 6"));
  view7.setText(F("Item 7"));
  view8.setText(F("Item 8"));
  view9.setText(F("Item 9"));
  view10.setText(F("Item 10"));
}

void onTick(LcdPage& page, LcdNavigator* navigator) {
  switch (action) {
    case UP:
      page.selectPreviousView();
      break;
    case DOWN:
      page.selectNextView();
      break;
    case CLICK:
      switch (page.getSelectedViewId()) {
        case BACK_CHARMAP_VIEW_ID:
          // navigator->navigateTo(PAGE_ID);
          // navigator->navigateBack(); // Requires LcdPager<BACK_STACK_SIZE> pager(pages);
          break;
        case VIEW_1_ID:
          // ...
          break;
      }
      break;
  }
}

LcdView* row0[] = { &backCharmapView, &menuTitleView };
LcdView* row1[] = { &view1 };
LcdView* row2[] = { &view2 };
LcdView* row3[] = { &view3 };
LcdView* row4[] = { &view4 };
LcdView* row5[] = { &view5 };
LcdView* row6[] = { &view6 };
LcdView* row7[] = { &view7 };
LcdView* row8[] = { &view8 };
LcdView* row9[] = { &view9 };
LcdView* row10[] = { &view10 };
LcdPageRow rows[] = {
  LcdPageRow(row0),
  LcdPageRow(row1),
  LcdPageRow(row2),
  LcdPageRow(row3),
  LcdPageRow(row4),
  LcdPageRow(row5),
  LcdPageRow(row6),
  LcdPageRow(row7),
  LcdPageRow(row8),
  LcdPageRow(row9),
  LcdPageRow(row10),
};

LcdPageLayout layout(rows);
LcdPage page(lcd, MENU_PAGE_ID, layout, nullptr, onTick);
}
