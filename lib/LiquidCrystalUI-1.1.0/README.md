# LiquidCrystalUI - Library
A flexible UI framework for LCD1602, LCD2004, and other compatible character displays on Arduino.

## Features
* Easily build complex screens and menus in just a few lines of code ([examples](./examples/))
* `Page` — a screen builder with automatic lifecycle handling for views (supports both linear and grid layouts via `LcdRow` and `LcdLayout`)
* `Pager` — a page manager and navigation controller
* Multiple view types:
  * `LcdTextView`
  * `LcdFlashTextView`
  * `LcdScrollableTextView`
  * `LcdTextValueView`
  * `LcdCharView`
  * `LcdCharValueView`
  * `LcdCharmapView`
  * `LcdCharmapSelectableView` (`LcdBackCharmapView`, `LcdMenuCharmapView`, `LcdApplyCharmapView`)
  * `LcdSwitchView`
  * `LcdCheckBoxView`
  * `LcdProgressBarView`
  * `LcdGraphView`
  * `LcdCustomView`
* Fully compatible with other LCD libraries via the `ILcd` interface