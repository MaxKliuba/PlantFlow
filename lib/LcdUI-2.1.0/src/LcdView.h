#pragma once

#include <Arduino.h>
#include "LcdUtils.h"
#include "ILcd.h"

class LcdView {
  public:
    LcdView(
      ILcd& lcd,
      uint8_t id,
      uint8_t xPosition,
      uint8_t yPosition,
      bool isEnabled,
      bool isVisible
    ) : _lcd(lcd), _id(id), _xPosition(xPosition), _yPosition(yPosition) {
      setFlag(FLAG_ENABLED, isEnabled && isVisible);
      setFlag(FLAG_VISIBLE, isVisible);
      setFlag(FLAG_FOCUS_CHANGED, true);
    }

    void tick() {
      if (!getFlag(FLAG_VISIBLE)) {
        if (getFlag(FLAG_DRAWN)) {
          close();
        }

        return;
      }

      const bool isDataChanged = checkAndUpdateDataChanges();
      const bool shouldRedraw = !getFlag(FLAG_DRAWN) || isDataChanged || isFocusChanged();

      if (!shouldRedraw) {
        return;
      }

      draw();
    }

    virtual void clear() {
      _lcd.setCursorVisible(false);
      _lcd.setCursorBlinking(false);

      _lcd.setCursor(getXPosition(), getYPosition());
      for (uint8_t i = 0; i < getWidth(); i++) {
        _lcd.write(_BLANK_CHAR);
      }

      setFlag(FLAG_DRAWN, false);
    }

    void resetState() {
      setFlag(FLAG_SELECTED, false);
      setFlag(FLAG_EDITING, false);
    }

    void close(bool saveState = false) {
      clear();

      if (!saveState) {
        resetState();
      }
      setFlag(FLAG_DATA_CHANGED, false);
      setFlag(FLAG_FOCUS_CHANGED, true);
    }

    void select() {
      setFlag(FLAG_SELECTED, true);
      setFlag(FLAG_FOCUS_CHANGED, true);
    }

    void unselect() {
      setFlag(FLAG_SELECTED, false);
      setFlag(FLAG_FOCUS_CHANGED, true);
    }

    void beginEditing() {
      setFlag(FLAG_EDITING, true);
      setFlag(FLAG_FOCUS_CHANGED, true);
    }

    void endEditing() {
      setFlag(FLAG_EDITING, false);
      setFlag(FLAG_FOCUS_CHANGED, true);
    }

    void notifyDataChanged() {
      setFlag(FLAG_DATA_CHANGED, true);
    }

    virtual uint8_t getWidth() const = 0;

    uint8_t getId() const {
      return _id;
    }

    uint8_t getXPosition() const {
      switch (_xPosition) {
        case LCD_START_HORIZONTALLY: return 0;
        case LCD_CENTER_HORIZONTALLY: return (_lcd.getCols() - getWidth()) / 2;
        case LCD_END_HORIZONTALLY: return _lcd.getCols() - getWidth();
        default: return _xPosition;
      }
    }

    void setXPosition(uint8_t newXPosition) {
      _xPosition = newXPosition;
    }

    uint8_t getYPosition() const {
      return _yPosition;
    }

    void setYPosition(uint8_t newYPosition) {
      _yPosition = newYPosition;
    }

    bool isSelected() const {
      return getFlag(FLAG_SELECTED);
    }

    bool isEditing() const {
      return getFlag(FLAG_EDITING);
    }

    bool hasFocus() const {
      return getFlag(FLAG_SELECTED) || getFlag(FLAG_EDITING);
    }

    bool isEnabled() const {
      return getFlag(FLAG_ENABLED);
    }

    void setEnabled(bool enabled) {
      setFlag(FLAG_ENABLED, enabled);
      if (enabled) {
        setFlag(FLAG_VISIBLE, true);
      }
      notifyDataChanged();
    }

    bool isVisible() const {
      return getFlag(FLAG_VISIBLE);
    }

    void setVisible(bool visible) {
      setFlag(FLAG_VISIBLE, visible);
      if (!visible) {
        setFlag(FLAG_ENABLED, false);
      }
      notifyDataChanged();
    }

  protected:
    ILcd& _lcd;

    bool isFocusChanged() const {
      return getFlag(FLAG_FOCUS_CHANGED);
    }

    virtual uint8_t getActualWidth() const {
      return getWidth();
    }

    virtual bool checkAndUpdateDataChanges() {
      return getFlag(FLAG_DATA_CHANGED);
    }

    virtual void draw() {
      const uint8_t width = getWidth();
      const uint8_t actualWidth = getActualWidth();
      const uint8_t paddingWidth = width > actualWidth ? width - actualWidth : 0;

      _lcd.setCursor(getXPosition() + actualWidth, getYPosition());
      for (uint8_t i = 0; i < paddingWidth; i++) {
        _lcd.write(_BLANK_CHAR);
      }

      setFlag(FLAG_DRAWN, true);
      setFlag(FLAG_DATA_CHANGED, false);
      setFlag(FLAG_FOCUS_CHANGED, false);
    }

  private:
    const uint8_t _id;
    uint8_t _xPosition;
    uint8_t _yPosition;
    uint8_t _flags = 0;

    static constexpr uint8_t FLAG_ENABLED       = 1 << 0;
    static constexpr uint8_t FLAG_VISIBLE       = 1 << 1;
    static constexpr uint8_t FLAG_DRAWN         = 1 << 2;
    static constexpr uint8_t FLAG_DATA_CHANGED  = 1 << 3;
    static constexpr uint8_t FLAG_FOCUS_CHANGED = 1 << 4;
    static constexpr uint8_t FLAG_SELECTED      = 1 << 5;
    static constexpr uint8_t FLAG_EDITING       = 1 << 6;

    inline bool getFlag(uint8_t flag) const {
      return _flags & flag;
    }

    inline void setFlag(uint8_t flag, bool value) {
      if (value) {
        _flags |= flag;
      } else {
        _flags &= ~flag;
      }
    }
};


class LcdPointerSelectableView : public LcdView {
  public:
    LcdPointerSelectableView(
      ILcd& lcd,
      uint8_t id,
      uint8_t xPosition,
      uint8_t yPosition,
      bool isEnabled,
      bool isVisible
    ) : LcdView(lcd, id, xPosition, yPosition, isEnabled, isVisible) {}

    void clear() override {
      LcdView::clear();

      if (isEnabled()) {
        _lcd.setCursor(getXPosition() - 1, getYPosition());
        _lcd.write(_BLANK_CHAR);
      }
    }

  protected:
    virtual void draw() override {
      LcdView::draw();

      _lcd.setCursorVisible(false);
      _lcd.setCursorBlinking(false);

      if (isEnabled()) {
        const uint8_t x = getXPosition();
        const uint8_t y = getYPosition();

        if (isEditing()) {
          _lcd.createChar(_POINTER_CHARMAP_LOCATION, _SELECTED_POINTER_CHARMAP);
          _lcd.setCursor(x - 1, y);
          _lcd.write(_POINTER_CHARMAP_LOCATION);
        } else if (isSelected()) {
          _lcd.createChar(_POINTER_CHARMAP_LOCATION, _POINTER_CHARMAP);
          _lcd.setCursor(x - 1, y);
          _lcd.write(_POINTER_CHARMAP_LOCATION);
        } else {
          _lcd.setCursor(x - 1, y);
          _lcd.write(_BLANK_CHAR);
        }
      }
    }
};


class LcdTextView : public LcdPointerSelectableView {
  public:
    LcdTextView(
      ILcd& lcd,
      uint8_t id,
      uint8_t xPosition,
      uint8_t yPosition,
      const char* text,
      bool isEnabled = true,
      bool isVisible = true
    ) : LcdPointerSelectableView(lcd, id, xPosition, yPosition, isEnabled, isVisible), _text(text) {}

    uint8_t getWidth() const override {
      return _text ? strlen(_text) : 0;
    }

    String getText() const {
      return _text;
    }

    void setText(const char* text) {
      _text = text;
      notifyDataChanged();
    }

  private:
    const char* _text;

    void draw() override {
      LcdPointerSelectableView::draw();

      if (_text) {
        _lcd.setCursor(getXPosition(), getYPosition());
        _lcd.print(_text);
      }
    }
};


class LcdFlashTextView : public LcdPointerSelectableView {
  public:
    LcdFlashTextView(
      ILcd& lcd,
      uint8_t id,
      uint8_t xPosition,
      uint8_t yPosition,
      bool isEnabled = true,
      bool isVisible = true
    ) : LcdPointerSelectableView(lcd, id, xPosition, yPosition, isEnabled, isVisible) {}

    uint8_t getWidth() const override {
      return _text ? strlen_P((PGM_P)_text) : 0;
    }

    const __FlashStringHelper* getText() const {
      return _text;
    }

    void setText(const __FlashStringHelper* text) {
      _text = text;
      notifyDataChanged();
    }

  private:
    const __FlashStringHelper* _text = nullptr;

    void draw() override {
      LcdPointerSelectableView::draw();

      if (_text) {
        _lcd.setCursor(getXPosition(), getYPosition());
        _lcd.print(_text);
      }
    }
};


class LcdScrollableTextView : public LcdPointerSelectableView {
  public:
    LcdScrollableTextView(
      ILcd& lcd,
      uint8_t id,
      uint8_t xPosition,
      uint8_t yPosition,
      uint8_t width,
      const char* text,
      bool isScrollOnlyWhenFocused = true,
      LcdScrollPeriod scrollPeriod = LCD_SCROLL_NORMAL,
      bool isEnabled = true,
      bool isVisible = true
    ) : LcdPointerSelectableView(lcd, id, xPosition, yPosition, isEnabled, isVisible), 
        _width(width), _text(text), _scrollOnlyWhenFocused(isScrollOnlyWhenFocused), _scrollPeriod(scrollPeriod) {}

    uint8_t getWidth() const override {
      return _width;
    }

    void setWidth(uint8_t width) {
      _width = width;
      notifyDataChanged();
    }

    const char* getText() const {
      return _text;
    }

    void setText(const char* text) {
      _text = text;
      notifyDataChanged();
    }

    bool isScrollOnlyWhenFocused() const {
      return _scrollOnlyWhenFocused;
    }

    void setScrollOnlyWhenFocused(bool enabled) {
      _scrollOnlyWhenFocused = enabled;
    }

    LcdScrollPeriod getScrollPeriod() const {
      return _scrollPeriod;
    }

    void setScrollPeriod(LcdScrollPeriod scrollPeriod) {
      _scrollPeriod = scrollPeriod;
    }

  private:
    uint8_t _width;
    const char* _text;
    bool _scrollOnlyWhenFocused;
    LcdScrollPeriod _scrollPeriod;
    uint32_t _scrollingTimer = 0;
    uint8_t _firstCharIndex = 0;

    uint8_t getActualWidth() const override {
      return _text ? strlen(_text) : 0;
    }

    bool checkAndUpdateDataChanges() override {
      const uint32_t now = millis();
      const bool isChanged = LcdPointerSelectableView::checkAndUpdateDataChanges();

      if (isChanged || isFocusChanged()) {
        _firstCharIndex = 0;
        _scrollingTimer = now;
      }

      const uint8_t textLength = getActualWidth();
      const bool shouldScroll = textLength > _width && 
                                (!_scrollOnlyWhenFocused || hasFocus()) && 
                                (now - _scrollingTimer >= _scrollPeriod);
      if (shouldScroll) {
        _scrollingTimer = now;
        _firstCharIndex = textLength < _firstCharIndex ? 0 : _firstCharIndex + 1;

        return true;
      }

      return isChanged;
    }

    void draw() override {
      LcdPointerSelectableView::draw();

      if (!_text || _width == 0) {
        return;
      }

      const uint8_t x = getXPosition();
      const uint8_t y = getYPosition();
      _lcd.setCursor(x, y);

      const uint8_t textLength = getActualWidth();
      if (textLength > _width) {
        if (!_scrollOnlyWhenFocused || hasFocus()) {
          const uint8_t extendedLength = textLength + 2;
          for (uint8_t i = 0; i < _width; i++) {
            uint8_t index = _firstCharIndex + i;
            if (index >= extendedLength) {
              index -= extendedLength;
            }
            index < textLength ? _lcd.write(_text[index]) : _lcd.write(_BLANK_CHAR);
          }
        } else {
          for (uint8_t i = 0; i < _width - 1; i++) {
            i < textLength ? _lcd.write(_text[i]) : _lcd.write(_BLANK_CHAR);
          }

          _lcd.createChar(_ELLIPSIS_CHARMAP_LOCATION, _ELLIPSIS_CHARMAP);
          _lcd.setCursor(x + _width - 1, y);
          _lcd.write(_ELLIPSIS_CHARMAP_LOCATION);
        }
      } else {
        _lcd.print(_text);
      }
    }
};

template <size_t N>
class LcdTextValueView : public LcdPointerSelectableView {
  public:
    LcdTextValueView(
      ILcd& lcd,
      uint8_t id,
      uint8_t xPosition,
      uint8_t yPosition,
      const char* (*getValue)(),
      bool isEnabled = true,
      bool isVisible = true
    ) : LcdPointerSelectableView(lcd, id, xPosition, yPosition, isEnabled, isVisible), _getValue(getValue) {
      _prevValue[0] = '\0';
    }

    uint8_t getWidth() const override {
      return N;
    }

    void setValueCallback(const char* (*getValue)()) {
      _getValue = getValue;
      notifyDataChanged();
    }

  private:
    const char* (*_getValue)();
    char _prevValue[N + 1];

    uint8_t getActualWidth() const override {
      return _getValue ? strlen(_getValue()) : 0;
    }

    bool checkAndUpdateDataChanges() override {
      if (_getValue) {
        const char* currentValue = _getValue();
        if (currentValue && strncmp(_prevValue, currentValue, N) != 0) {
          strncpy(_prevValue, currentValue, N);
          _prevValue[N] = '\0';

          return true;
        }
      }

      return LcdPointerSelectableView::checkAndUpdateDataChanges();
    }

    void draw() override {
      LcdPointerSelectableView::draw();

      _lcd.setCursor(getXPosition(), getYPosition());
      _lcd.print(_prevValue);
    }
};


class LcdCursorSelectableView : public LcdView {
  public:
    LcdCursorSelectableView(
      ILcd& lcd,
      uint8_t id,
      uint8_t xPosition,
      uint8_t yPosition,
      bool isEnabled = true,
      bool isVisible = true
    ) : LcdView(lcd, id, xPosition, yPosition, isEnabled, isVisible) {}

  protected:
    void draw() override {
      LcdView::draw();

      _lcd.setCursor(getXPosition(), getYPosition());
      if (isEditing()) {
        _lcd.setCursorVisible(true);
        _lcd.setCursorBlinking(true);
      } else if (isSelected()) {
        _lcd.setCursorVisible(true);
        _lcd.setCursorBlinking(false);
      } else {
        _lcd.setCursorVisible(false);
        _lcd.setCursorBlinking(false);
      }
    }
};


class LcdCharView : public LcdCursorSelectableView {
  public:
    LcdCharView(
      ILcd& lcd,
      uint8_t id,
      uint8_t xPosition,
      uint8_t yPosition,
      char charValue,
      bool isEnabled = true,
      bool isVisible = true
    ) : LcdCursorSelectableView(lcd, id, xPosition, yPosition, isEnabled, isVisible), _charValue(charValue) {}

    uint8_t getWidth() const override {
      return 1;
    }

    char getChar() const {
      return _charValue;
    }

    void setChar(char charValue) {
      _charValue = charValue;
      notifyDataChanged();
    }

  private:
    char _charValue;
    char _prevValue = '\0';

    bool checkAndUpdateDataChanges() override {
      if (_prevValue != _charValue) {
        _prevValue = _charValue;

        return true;
      }

      return LcdCursorSelectableView::checkAndUpdateDataChanges();
    }

    void draw() override {
      _lcd.setCursor(getXPosition(), getYPosition());
      _lcd.write(_prevValue);

      LcdCursorSelectableView::draw();
    }
};


class LcdCharValueView : public LcdCursorSelectableView {
  public:
    LcdCharValueView(
      ILcd& lcd,
      uint8_t id,
      uint8_t xPosition,
      uint8_t yPosition,
      const char (*getValue)(),
      bool isEnabled = true,
      bool isVisible = true
    ) : LcdCursorSelectableView(lcd, id, xPosition, yPosition, isEnabled, isVisible), _getValue(getValue) {}

    uint8_t getWidth() const override {
      return 1;
    }

    void setValueCallback(const char (*getValue)()) {
      _getValue = getValue;
      notifyDataChanged();
    }

  private:
    const char (*_getValue)();
    char _prevValue = '\0';

    uint8_t getActualWidth() const override {
      return _getValue ? 1 : 0;
    }

    bool checkAndUpdateDataChanges() override {
      if (_getValue) {
        char currentValue = _getValue();
        if (_prevValue != currentValue) {
          _prevValue = currentValue;

          return true;
        }
      }

      return LcdCursorSelectableView::checkAndUpdateDataChanges();
    }

    void draw() override {
      _lcd.setCursor(getXPosition(), getYPosition());
      _lcd.write(_prevValue);

      LcdCursorSelectableView::draw();
    }
};


class LcdCharmapView : public LcdPointerSelectableView {
  public:
    LcdCharmapView(
      ILcd& lcd,
      uint8_t id,
      uint8_t xPosition,
      uint8_t yPosition,
      uint8_t charmapLocation,
      const uint8_t* charmap,
      bool isEnabled = true,
      bool isVisible = true
    ) : LcdPointerSelectableView(lcd, id, xPosition, yPosition, isEnabled, isVisible), 
        _charmapLocation(charmapLocation), _charmap(charmap) {}

    uint8_t getWidth() const override {
      return 1;
    }

    void setCharmap(uint8_t charmapLocation, const uint8_t* charmap) {
      _charmapLocation = charmapLocation;
      _charmap = charmap;
      notifyDataChanged();
    }

  private:
    uint8_t _charmapLocation;
    const uint8_t* _charmap;

    void draw() override {
      LcdPointerSelectableView::draw();

      _lcd.createChar(_charmapLocation, _charmap);
      _lcd.setCursor(getXPosition(), getYPosition());
      _lcd.write(_charmapLocation);
    }
};


class LcdCharmapSelectableView : public LcdView {
  public:
    LcdCharmapSelectableView(
      ILcd& lcd,
      uint8_t id,
      uint8_t xPosition,
      uint8_t yPosition,
      uint8_t charmapLocation,
      const uint8_t* charmap,
      const uint8_t* selectedCharmap,
      bool isEnabled = true,
      bool isVisible = true
    ) : LcdView(lcd, id, xPosition, yPosition, isEnabled, isVisible), 
        _charmapLocation(charmapLocation), _charmap(charmap), _selectedCharmap(selectedCharmap) {}

    uint8_t getWidth() const override {
      return 1;
    }

    void setCharmap(uint8_t charmapLocation, const uint8_t* charmap, const uint8_t* selectedCharmap) {
      _charmapLocation = charmapLocation;
      _charmap = charmap;
      _selectedCharmap = selectedCharmap;
      notifyDataChanged();
    }

  protected:
    void draw() override {
      LcdView::draw();

      _lcd.createChar(_charmapLocation, isSelected() ? _selectedCharmap : _charmap);
      _lcd.setCursor(getXPosition(), getYPosition());
      _lcd.write(_charmapLocation);
    }

  private:
    uint8_t _charmapLocation;
    const uint8_t* _charmap;
    const uint8_t* _selectedCharmap;
};


class LcdBackCharmapView : public LcdCharmapSelectableView {
  public:
    LcdBackCharmapView(
      ILcd& lcd,
      uint8_t id,
      uint8_t xPosition,
      uint8_t yPosition,
      bool isEnabled = true,
      bool isVisible = true
    ) : LcdCharmapSelectableView(
        lcd, id, xPosition, yPosition,
        _BACK_ARROW_CHARMAP_LOCATION, _BACK_ARROW_CHARMAP, _SELECTED_BACK_ARROW_CHARMAP,
        isEnabled, isVisible) {}
};


class LcdMenuCharmapView : public LcdCharmapSelectableView {
  public:
    LcdMenuCharmapView(
      ILcd& lcd,
      uint8_t id,
      uint8_t xPosition,
      uint8_t yPosition,
      bool isEnabled = true,
      bool isVisible = true
    ) : LcdCharmapSelectableView(
        lcd, id, xPosition, yPosition,
        _MENU_CHARMAP_LOCATION, _MENU_CHARMAP, _SELECTED_MENU_CHARMAP,
        isEnabled, isVisible) {}
};


class LcdSettingsCharmapView : public LcdCharmapSelectableView {
  public:
    LcdSettingsCharmapView(
      ILcd& lcd,
      uint8_t id,
      uint8_t xPosition,
      uint8_t yPosition,
      bool isEnabled = true,
      bool isVisible = true
    ) : LcdCharmapSelectableView(
        lcd, id, xPosition, yPosition,
        _SETTINGS_CHARMAP_LOCATION, _SETTINGS_CHARMAP, _SELECTED_SETTINGS_CHARMAP,
        isEnabled, isVisible) {}
};


class LcdApplyCharmapView : public LcdCharmapSelectableView {
  public:
    LcdApplyCharmapView(
      ILcd& lcd,
      uint8_t id,
      uint8_t xPosition,
      uint8_t yPosition,
      bool isEnabled = true,
      bool isVisible = true
    ) : LcdCharmapSelectableView(
        lcd, id, xPosition, yPosition,
        _APPLY_CHARMAP_LOCATION, _APPLY_CHARMAP, _SELECTED_APPLY_CHARMAP,
        isEnabled, isVisible) {}
};


class LcdCheckableView : public LcdPointerSelectableView {
  public:
    LcdCheckableView(
      ILcd& lcd,
      uint8_t id,
      uint8_t xPosition,
      uint8_t yPosition,
      const bool (*getValue)(),
      bool isEnabled,
      bool isVisible
    ) : LcdPointerSelectableView(lcd, id, xPosition, yPosition, isEnabled, isVisible), _getValue(getValue) {}

    void setValueCallback(const bool (*getValue)()) {
      _getValue = getValue;
      notifyDataChanged();
    }

  protected:
    bool checkAndUpdateDataChanges() override {
      if (_getValue) {
        const bool currentValue = _getValue();
        if (_prevValue != currentValue) {
          _prevValue = currentValue;

          return true;
        }
      }

      return LcdPointerSelectableView::checkAndUpdateDataChanges();
    }

    void draw() override {
      LcdPointerSelectableView::draw();

      _prevValue ? drawChecked() : drawUnchecked();
    }

    virtual void drawChecked() = 0;

    virtual void drawUnchecked() = 0;

  private:
    const bool (*_getValue)();
    bool _prevValue = false;
};


class LcdSwitchView : public LcdCheckableView {
  public:
    LcdSwitchView(
      ILcd& lcd,
      uint8_t id,
      uint8_t xPosition,
      uint8_t yPosition,
      const bool (*getValue)(),
      bool isEnabled = true,
      bool isVisible = true
    ) : LcdCheckableView(lcd, id, xPosition, yPosition, getValue, isEnabled, isVisible) {}

    uint8_t getWidth() const override {
      return 2;
    }

  private:
    void drawChecked() override {
      _lcd.createChar(_LEFT_BORDER_CHARMAP_LOCATION, _LEFT_BORDER_CHARMAP);
      _lcd.setCursor(getXPosition(), getYPosition());
      _lcd.write(_LEFT_BORDER_CHARMAP_LOCATION);
      _lcd.write(_FILLED_CHAR);
    }

    void drawUnchecked() override {
      _lcd.createChar(_RIGHT_BORDER_CHARMAP_LOCATION, _RIGHT_BORDER_CHARMAP);
      _lcd.setCursor(getXPosition(), getYPosition());
      _lcd.write(_FILLED_CHAR);
      _lcd.write(_RIGHT_BORDER_CHARMAP_LOCATION);
    }
};


class LcdCheckBoxView : public LcdCheckableView {
  public:
    LcdCheckBoxView(
      ILcd& lcd,
      uint8_t id,
      uint8_t xPosition,
      uint8_t yPosition,
      const bool (*getValue)(),
      bool isEnabled = true,
      bool isVisible = true
    ) : LcdCheckableView(lcd, id, xPosition, yPosition, getValue, isEnabled, isVisible) {}

    uint8_t getWidth() const override {
      return 1;
    }

  private:
    void drawChecked() override {
      _lcd.setCursor(getXPosition(), getYPosition());
      _lcd.write(_FILLED_CHAR);
    }

    void drawUnchecked() override {
      _lcd.createChar(_OUTLINE_BORDER_CHARMAP_LOCATION, _OUTLINE_BORDER_CHARMAP);
      _lcd.setCursor(getXPosition(), getYPosition());
      _lcd.write(_OUTLINE_BORDER_CHARMAP_LOCATION);
    }
};


class LcdProgressBarView : public LcdPointerSelectableView {
  public:
    LcdProgressBarView(
      ILcd& lcd,
      uint8_t id,
      uint8_t xPosition,
      uint8_t yPosition,
      uint8_t width,
      const uint8_t (*getValue)(),
      uint8_t minValue,
      uint8_t maxValue,
      bool isEnabled = true,
      bool isVisible = true
    ) : LcdPointerSelectableView(lcd, id, xPosition, yPosition, isEnabled, isVisible), 
        _width(width), _getValue(getValue), _minValue(minValue), _maxValue(maxValue) {}

    uint8_t getWidth() const override {
      return _width;
    }

    void setWidth(uint8_t width) {
      _width = width;
      notifyDataChanged();
    }

    void setValueCallback(const uint8_t (*getValue)()) {
      _getValue = getValue;
      notifyDataChanged();
    }

    uint8_t getMinValue() const {
      return _minValue;
    }

    void setMinValue(uint8_t minValue) {
      _minValue = minValue;
      notifyDataChanged();
    }

    uint8_t getMaxValue() const {
      return _maxValue;
    }

    void setMaxValue(uint8_t maxValue) {
      _maxValue = maxValue;
      notifyDataChanged();
    }

  private:
    uint8_t _width;
    const uint8_t (*_getValue)();
    uint8_t _minValue;
    uint8_t _maxValue;
    uint8_t _prevValue = 0;
    uint8_t _prevNormalizedValue = 0;

    bool checkAndUpdateDataChanges() override {
      if (_getValue) {
        uint8_t currentValue = _getValue();
        if (_prevValue != currentValue) {
          _prevValue = currentValue;
          
          uint8_t normalizedValue = umap(currentValue, _minValue, _maxValue, 0, _width);
          if (_prevNormalizedValue != normalizedValue) {
            _prevNormalizedValue = normalizedValue;

            return true;
          }
        }
      }

      return LcdPointerSelectableView::checkAndUpdateDataChanges();
    }

    void draw() override {
      LcdPointerSelectableView::draw();

      if (_width == 0) {
        return;
      }

      const uint8_t x = getXPosition();
      const uint8_t y = getYPosition();

      if (_prevNormalizedValue == 0) {
        _lcd.createChar(_PROGRESS_BAR_LEFT_CHARMAP_LOCATION, _PROGRESS_BAR_LEFT_CHARMAP);
        _lcd.setCursor(x, y);
        _lcd.write(_PROGRESS_BAR_LEFT_CHARMAP_LOCATION);
      }

      _lcd.setCursor(x, y);
      for (uint8_t i = 0; i < _prevNormalizedValue; i++) {
        _lcd.write(_FILLED_CHAR);
      }

      if (_prevNormalizedValue < _width) {
        _lcd.createChar(_PROGRESS_BAR_MIDDLE_CHARMAP_LOCATION, _PROGRESS_BAR_MIDDLE_CHARMAP);
        _lcd.setCursor(x + _prevNormalizedValue + (_prevNormalizedValue == 0 ? 1 : 0), y);
        for (uint8_t i = 0; i < _width - _prevNormalizedValue - 1; i++) {
          _lcd.write(_PROGRESS_BAR_MIDDLE_CHARMAP_LOCATION);
        }

        _lcd.createChar(_PROGRESS_BAR_RIGHT_CHARMAP_LOCATION, _PROGRESS_BAR_RIGHT_CHARMAP);
        _lcd.setCursor(x + _width - 1, y);
        _lcd.write(_PROGRESS_BAR_RIGHT_CHARMAP_LOCATION);
      }
    }
};


class LcdGraphView : public LcdView {
  public:
    template<size_t N>
    LcdGraphView(
      ILcd& lcd,
      uint8_t id,
      uint8_t xPosition,
      uint8_t yPosition,
      uint8_t width,
      uint8_t height,
      const uint8_t (&values)[N],
      uint8_t minValue,
      uint8_t maxValue,
      bool isEnabled = false,
      bool isVisible = true
    ) : LcdView(lcd, id, xPosition, yPosition, isEnabled, isVisible),
        _width(width), _height(height), _values(values), _size(N), _minValue(minValue), _maxValue(maxValue) {}

    void clear() override {
      LcdView::clear();

      const uint8_t baseX = getXPosition();
      const uint8_t baseY = getYPosition();

      for (uint8_t y = 0; y < _height; y++) {
        _lcd.setCursor(baseX, baseY + y);
        for (uint8_t x = 0; x < _width; x++) {
          _lcd.write(_BLANK_CHAR);
        }
      }
    }

    uint8_t getWidth() const override {
      return _width;
    }

    void setWidth(uint8_t width) {
      _width = width;
      notifyDataChanged();
    }

    uint8_t getHeight() const {
      return _height;
    }

    void setHeight(uint8_t height) {
      _height = height;
      notifyDataChanged();
    }

    template <size_t N>
    void setValues(const uint8_t (&values)[N]) {
      _values = values;
      _size = N;
      notifyDataChanged();
    }

    uint8_t getMinValue() const {
      return _minValue;
    }

    void setMinValue(uint8_t minValue) {
      _minValue = minValue;
      notifyDataChanged();
    }

    uint8_t getMaxValue() const {
      return _maxValue;
    }

    void setMaxValue(uint8_t maxValue) {
      _maxValue = maxValue;
      notifyDataChanged();
    }

  private:
    uint8_t _width;
    uint8_t _height;
    const uint8_t* _values;
    uint8_t _size;
    uint8_t _minValue;
    uint8_t _maxValue;

    void draw() override {
      LcdView::draw();

      if (!_values || _size == 0 || _width == 0 || _height == 0) {
        return;
      }

      _lcd.createChar(_GRAPH_1_CHARMAP_LOCATION, _GRAPH_1_CHARMAP);
      _lcd.createChar(_GRAPH_2_CHARMAP_LOCATION, _GRAPH_2_CHARMAP);
      _lcd.createChar(_GRAPH_3_CHARMAP_LOCATION, _GRAPH_3_CHARMAP);
      _lcd.createChar(_GRAPH_4_CHARMAP_LOCATION, _GRAPH_4_CHARMAP);
      _lcd.createChar(_GRAPH_5_CHARMAP_LOCATION, _GRAPH_5_CHARMAP);
      _lcd.createChar(_GRAPH_6_CHARMAP_LOCATION, _GRAPH_6_CHARMAP);
      _lcd.createChar(_GRAPH_7_CHARMAP_LOCATION, _GRAPH_7_CHARMAP);

      const uint8_t baseX = getXPosition();
      const uint8_t baseY = getYPosition();

      for (uint8_t x = 0; x < _width; x++) {
        const uint8_t index = x * _size / _width;
        const uint8_t value = umap(_values[index], _minValue, _maxValue, 1, _height * LCD_CHARMAP_HEIGHT);
        const uint8_t partialChar = value % LCD_CHARMAP_HEIGHT;
        uint8_t filledChars = value / LCD_CHARMAP_HEIGHT;

        uint8_t xPos = baseX + x;
        uint8_t yPos = baseY + _height - 1;

        for (uint8_t y = 0; y < filledChars; y++) {
          _lcd.setCursor(xPos, yPos - y);
          _lcd.write(_FILLED_CHAR);
        }

        if (partialChar) {
          _lcd.setCursor(xPos, yPos - filledChars);
          _lcd.write(_GRAPH_CHARMAP_LOCATIONS[partialChar - 1]);
          filledChars++;
        }

        for (int8_t y = yPos - filledChars; y >= baseY; y--) {
          _lcd.setCursor(xPos, y);
          _lcd.write(_BLANK_CHAR);
        }
      }
    }
};


class LcdCustomView : public LcdPointerSelectableView {
  public:
    LcdCustomView(
      ILcd& lcd,
      uint8_t id,
      uint8_t xPosition,
      uint8_t yPosition,
      void (*onDraw)(ILcd&, LcdView&),
      void (*onClear)(ILcd&, LcdView&),
      bool isEnabled = true,
      bool isVisible = true
    ) : LcdPointerSelectableView(lcd, id, xPosition, yPosition, isEnabled, isVisible), 
        _onDraw(onDraw), _onClear(onClear) {}

    void clear() {
      LcdPointerSelectableView::clear();

      if (_onClear) {
        _onClear(_lcd, *this);
      }
    }

    uint8_t getWidth() const override {
      return 0;
    }

    void setOnDrawCallback(void (*onDraw)(ILcd&, LcdView&)) {
      _onDraw = onDraw;
      notifyDataChanged();
    }

    void setOnClearCallback(void (*onClear)(ILcd&, LcdView&)) {
      _onClear = onClear;
      notifyDataChanged();
    }

  private:
    void (*_onDraw)(ILcd&, LcdView&);
    void (*_onClear)(ILcd&, LcdView&);

    void draw() override {
      LcdPointerSelectableView::draw();

      if (_onDraw) {
        _onDraw(_lcd, *this);
      }
    }
};