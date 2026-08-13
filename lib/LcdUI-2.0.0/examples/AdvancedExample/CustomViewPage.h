namespace CustomViewPage {
const byte BACK_CHARMAP_VIEW_ID = 0;
const byte CUSTOM_VIEW_ID = 1;

void onDraw(ILcd& lcd, LcdView& view) {
  for (uint8_t i = 0; i < 2; i++) {
    lcd.setCursor(view.getXPosition(), i);
    lcd.print(F("+-----------+"));
  }
}

void onClear(ILcd& lcd, LcdView& view) {
  for (uint8_t i = 0; i < 2; i++) {
    lcd.setCursor(view.getXPosition(), i);
    for (uint8_t j = 0; j < 13; j++) {
      lcd.write(_BLANK_CHAR);
    }
  }
}

LcdBackCharmapView backCharmapView(lcd, BACK_CHARMAP_VIEW_ID, LCD_START_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdCustomView customView(lcd, CUSTOM_VIEW_ID, 3, LCD_AUTO_VERTICALLY, onDraw, onClear);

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

LcdView* row0[] = { &backCharmapView, &customView };
LcdPageRow rows[] = {
  LcdPageRow(row0),
};
LcdPageLayout layout(rows);
LcdPage page(lcd, CUSTOM_VIEW_PAGE_ID, layout, nullptr, onTick, nullptr, false);
}
