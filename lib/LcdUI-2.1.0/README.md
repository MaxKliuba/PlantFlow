# LcdUI - Library
A flexible UI framework for LCD1602, LCD2004, and other compatible character LCDs for Arduino.

## Features
* Easily build complex screens and menus in just a few lines of code ([examples](./examples/)).
* `LcdPage` — a screen with automatic lifecycle handling for views (supports both linear and grid layouts via `LcdPageRow` and `LcdPageLayout`).
* `LcdPager` — a page manager supporting page navigation with an optional back stack, page state preservation, and argument passing.
* Built-in `LcdView` types:
  * `LcdTextView`
  * `LcdEmptyView`
  * `LcdFlashTextView`
  * `LcdHScrollTextView`, `LcdVScrollTextView`
  * `LcdTextValueView`
  * `LcdCharView`
  * `LcdCharValueView`
  * `LcdCharmapView`
  * `LcdCharmapSelectableView` (`LcdBackCharmapView`, `LcdMenuCharmapView`, `LcdSettingsCharmapView`, `LcdApplyCharmapView`)
  * `LcdSwitchView`
  * `LcdCheckBoxView`
  * `LcdProgressBarView`
  * `LcdGraphView`
  * `LcdCustomView`
* Compatible with any LCD library through the `ILcd` interface.

## Structure
```text
LcdPager
├── LcdPage
│   └── LcdPageLayout
│       ├── LcdPageRow
│       │   ├── LcdView
│       │   └── ...
│       └── ...
└── ...
```

## API Overview
The following snippets demonstrate the basic concepts of LcdUI.

#### Initialize LcdUI
```cpp
#include <LcdUI.h>
#include <LcdI2C.h>

#define LCD_ADDRESS 0x3f // 0x3f or 0x27
#define LCD_COLS 16
#define LCD_ROWS 2

LiquidCrystal_I2C _lcd(LCD_ADDRESS, LCD_COLS, LCD_ROWS);
LcdI2C lcd(_lcd, LCD_COLS, LCD_ROWS);

void setup() {
  lcd.init();
  lcd.setBacklight(true);
}
```

#### Create views
```cpp
const byte BACK_CHARMAP_VIEW_ID = 0;
const byte TITLE_VIEW_ID = 1;
const byte VIEW_1_ID = 2;

LcdBackCharmapView backCharmapView(lcd, BACK_CHARMAP_VIEW_ID, LCD_START_HORIZONTALLY, LCD_AUTO_VERTICALLY);
LcdTextView menuTitleView(lcd, TITLE_VIEW_ID, LCD_CENTER_HORIZONTALLY, LCD_AUTO_VERTICALLY, "MENU", false);
LcdTextView view1(lcd, VIEW_1_ID, 1, LCD_AUTO_VERTICALLY, "Item 1");
```

#### Create a page
```cpp
const byte MENU_PAGE_ID = 0;

void onInit(LcdPage& page, LcdNavigator* navigator) {}
void onTick(LcdPage& page, LcdNavigator* navigator) {}
void onClose(LcdPage& page, LcdNavigator* navigator) {}

LcdView* row0[] = { &backCharmapView, &menuTitleView };
LcdView* row1[] = { &view1 };
LcdPageRow rows[] = {
  LcdPageRow(row0),
  LcdPageRow(row1),
};

LcdPageLayout layout(rows);
LcdPage menuPage(lcd, MENU_PAGE_ID, layout, onInit, onTick, onClose);
```

#### Run the UI
```cpp
#define BACK_STACK_SIZE 2

LcdPage* pages[] = {
  &menuPage,
  &settingsPage,
};
LcdPager<BACK_STACK_SIZE> pager(pages);

void loop() {
  pager.tick();
}
```

#### Navigate between pages
```cpp
navigator->navigateTo(MENU_PAGE_ID);

navigator->navigateTo(
  MENU_PAGE_ID,
  1, // primitive argument
  true // saveState
);

navigator->navigateTo(
  SETTINGS_PAGE_ID,
  &settings // pointer argument
);

navigator->navigateBackTo(MENU_PAGE_ID);

navigator->navigateBack();
```

#### Receive navigation arguments
```cpp
byte index = navigator->getArgumentAs<byte>();

MySettings* settings = navigator->getArgumentAsPtrTo<MySettings>();
```