namespace SetValuesPage {
const byte BACK_CHARMAP_VIEW_ID = 0;
const byte TITLE_VIEW_ID = 1;
const byte TEXT_VALUE_LABEL_VIEW_ID = 2;
const byte TEXT_VALUE_VIEW_ID = 3;
const byte CHAR_VALUE_LABEL_VIEW_ID = 4;
const byte CHAR_VALUE_VIEW_ID = 5;
const byte SWITCH_LABEL_VIEW_ID = 6;
const byte SWITCH_VIEW_ID = 7;
const byte CHECKBOX_LABEL_VIEW_ID = 8;
const byte CHECKBOX_VIEW_ID = 9;

const char* getTextValue() {
  static char buffer[4];
  snprintf(buffer, sizeof(buffer), "%u", state.values.textValue);
  return buffer;
}

char getCharValue() {
  return state.values.charValue;
}

bool getSwitchValue() {
  return state.values.switchValue;
}

bool getCheckBoxValue() {
  return state.values.checkBoxValue;
}

LcdBackCharmapView backCharmapView(lcd, BACK_CHARMAP_VIEW_ID, LCD_START_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdFlashTextView titleView(lcd, TITLE_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY, false);
LcdFlashTextView textValueLabelView(lcd, TEXT_VALUE_LABEL_VIEW_ID, 1, LCD_AUTO_VERTICALLY);
LcdTextValueView<3> textValueView(lcd, TEXT_VALUE_VIEW_ID, 6, LCD_AUTO_VERTICALLY, getTextValue, false);
LcdFlashTextView charValueLabelView(lcd, CHAR_VALUE_LABEL_VIEW_ID, 1, LCD_AUTO_VERTICALLY, false);
LcdCharValueView charValueView(lcd, CHAR_VALUE_VIEW_ID, 6, LCD_AUTO_VERTICALLY, getCharValue);
LcdSwitchView switchView(lcd, SWITCH_VIEW_ID, 1, LCD_AUTO_VERTICALLY, getSwitchValue);
LcdFlashTextView switchLabelView(lcd, SWITCH_LABEL_VIEW_ID, 4, LCD_AUTO_VERTICALLY, false);
LcdCheckBoxView checkBoxView(lcd, CHECKBOX_VIEW_ID, 1, LCD_AUTO_VERTICALLY, getCheckBoxValue);
LcdFlashTextView checkBoxLabelView(lcd, CHECKBOX_LABEL_VIEW_ID, 3, LCD_AUTO_VERTICALLY, false);

void initViews() {
  titleView.setText(F("|SET VALUES|"));
  textValueLabelView.setText(F("Text:"));
  charValueLabelView.setText(F("Char:"));
  switchLabelView.setText(F("switch"));
  checkBoxLabelView.setText(F("checkbox"));
}

void onTick(LcdPage& page, LcdNavigator* navigator) {
  if (enc.isTurn()) {
    if (page.getSelectedViewId() == textValueLabelView.getId() && textValueLabelView.isEditing()) {
      enc.isRight() ? state.values.textValue++ : state.values.textValue--;
    } else if (page.getSelectedViewId() == charValueView.getId() && charValueView.isEditing()) {
      enc.isRight() ? state.values.charValue++ : state.values.charValue--;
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
      case TEXT_VALUE_LABEL_VIEW_ID:
        !textValueLabelView.isEditing() ? textValueLabelView.beginEditing() : textValueLabelView.endEditing();
        break;
      case CHAR_VALUE_VIEW_ID:
        !charValueView.isEditing() ? charValueView.beginEditing() : charValueView.endEditing();
        break;
      case SWITCH_VIEW_ID:
        state.values.switchValue = !state.values.switchValue;
        break;
      case CHECKBOX_VIEW_ID:
        state.values.checkBoxValue = !state.values.checkBoxValue;
        break;
    }
  }
}

LcdView* row0[] = { &backCharmapView, &titleView };
LcdView* row1[] = { &textValueLabelView, &textValueView };
LcdView* row2[] = { &charValueLabelView, &charValueView };
LcdView* row3[] = { &switchView, &switchLabelView };
LcdView* row4[] = { &checkBoxView, &checkBoxLabelView };
LcdPageRow rows[] = {
  LcdPageRow(row0),
  LcdPageRow(row1),
  LcdPageRow(row2),
  LcdPageRow(row3),
  LcdPageRow(row4),
};
LcdPageLayout layout(rows);
LcdPage page(lcd, SET_VALUES_PAGE_ID, layout, nullptr, onTick);
}
