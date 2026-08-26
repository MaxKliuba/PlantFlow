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
      if (!isVisible()) {
        if (isDrawn()) {
          close();
        }

        return;
      }

      const bool dataChanged = checkAndUpdateDataChanges();
      const bool shouldRedraw = !isDrawn() || dataChanged || isFocusChanged();

      if (!shouldRedraw) {
        return;
      }

      draw();
    }

    virtual void clear() {
      _lcd.setCursorVisible(false);
      _lcd.setCursorBlinking(false);

      const uint8_t baseX = getXPosition();
      const uint8_t baseY = getYPosition();

      for (uint8_t y = 0; y < getHeight(); y++) {
        _lcd.setCursor(baseX, baseY + y);
        for (uint8_t x = 0; x < getWidth(); x++) {
          _lcd.write(_BLANK_CHAR);
        }
      }

      setFlag(FLAG_DRAWN, false);
    }

    void resetState() {
      endEditing();
      unselect();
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
      if (isSelected() || !isEnabled()) {
        return;
      }

      setFlag(FLAG_SELECTED, true);
      setFlag(FLAG_FOCUS_CHANGED, true);
    }

    void unselect() {
      if (!isSelected()) {
        return;
      }

      endEditing();
      setFlag(FLAG_SELECTED, false);
      setFlag(FLAG_FOCUS_CHANGED, true);
    }

    void beginEditing() {
      if (isEditing() || !isEnabled()) {
        return;
      }

      select();
      setFlag(FLAG_EDITING, true);
      setFlag(FLAG_FOCUS_CHANGED, true);
    }

    void endEditing() {
      if (!isEditing()) {
        return;
      }

      setFlag(FLAG_EDITING, false);
      setFlag(FLAG_FOCUS_CHANGED, true);
    }

    void notifyDataChanged() {
      setFlag(FLAG_DATA_CHANGED, true);
    }

    virtual uint8_t getWidth() const = 0;

    virtual uint8_t getHeight() const {
      return 1;
    }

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
      return isSelected() || isEditing();
    }

    bool isEnabled() const {
      return getFlag(FLAG_ENABLED);
    }

    void setEnabled(bool enabled) {
      if (enabled) {
        setFlag(FLAG_VISIBLE, true);
      } else {
        endEditing();
        unselect();
      }

      setFlag(FLAG_ENABLED, enabled);
      notifyDataChanged();
    }

    bool isVisible() const {
      return getFlag(FLAG_VISIBLE);
    }

    void setVisible(bool visible) {
      if (!visible) {
        setFlag(FLAG_ENABLED, false);
        endEditing();
        unselect();
      }

      setFlag(FLAG_VISIBLE, visible);
      notifyDataChanged();
    }

  protected:
    ILcd& _lcd;

    bool isDrawn() const {
      return getFlag(FLAG_DRAWN);
    }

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


class LcdEmptyView : public LcdView {
  public:
    LcdEmptyView(
      ILcd& lcd,
      uint8_t xPosition,
      uint8_t yPosition,
      bool isEnabled = false
    ) : LcdView(lcd, LCD_DEFAULT_ID, xPosition, yPosition, isEnabled, isEnabled) {}

    uint8_t getWidth() const override {
      return 0;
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
      LcdScrollMode scrollMode,
      uint16_t scrollPeriod,
      bool isEnabled,
      bool isVisible
    ) : LcdPointerSelectableView(lcd, id, xPosition, yPosition, isEnabled, isVisible), 
        _width(width), _text(text), _scrollMode(scrollMode), _scrollPeriod(scrollPeriod) {}

    void scrollForward() {
      _firstCharIndex = stepScrollIndex(_firstCharIndex, true);
      _manualScrollChanged = true;
    }

    void scrollBackward() {
      _firstCharIndex = stepScrollIndex(_firstCharIndex, false);
      _manualScrollChanged = true;
    }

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

    LcdScrollMode getScrollMode() const {
      return _scrollMode;
    }

    void setScrollMode(LcdScrollMode mode) {
      _scrollMode = mode;
    }

    uint16_t getScrollPeriod() const {
      return _scrollPeriod;
    }

    void setScrollPeriod(uint16_t period) {
      _scrollPeriod = period;
    }

  protected:
    virtual uint8_t getScrollStep() const = 0;

  private:
    uint8_t _width;
    const char* _text;
    LcdScrollMode _scrollMode;
    uint16_t _scrollPeriod;
    uint32_t _scrollingTimer = 0;
    uint8_t _firstCharIndex = 0;
    bool _manualScrollChanged = false;

    bool checkAndUpdateDataChanges() override {
      const bool dataChanged = LcdPointerSelectableView::checkAndUpdateDataChanges();
      const bool manualScrollChanged = _manualScrollChanged;
      const uint32_t now = millis();

      _manualScrollChanged = false;

      if (dataChanged || isFocusChanged()) {
        _firstCharIndex = 0;
        _scrollingTimer = now;

        return true;
      }

      const bool canScroll = (_scrollMode == LCD_SCROLL_FOCUSED && hasFocus()) || _scrollMode == LCD_SCROLL_AUTO;
      const bool shouldScroll = (getTextLength() > _width * getHeight()) && canScroll && (now - _scrollingTimer >= _scrollPeriod);
      if (shouldScroll) {
        _firstCharIndex = stepScrollIndex(_firstCharIndex, true);
        _scrollingTimer = now;

        return true;
      }

      return manualScrollChanged;
    }

    void draw() override {
      LcdPointerSelectableView::draw();

      const char* text = getText();
      const uint8_t height = getHeight();

      if (!text || _width == 0 || height == 0) {
        return;
      }

      const uint8_t baseX = getXPosition();
      const uint8_t baseY = getYPosition();
      const uint8_t textLength = getTextLength();
      const bool hasOverflow = textLength > _width * height;

      for (uint8_t y = 0; y < height; y++) {
        _lcd.setCursor(baseX, baseY + y);

        for (uint8_t x = 0; x < _width; x++) {
          uint8_t index = y * _width + x;
          if (hasOverflow) {
            index = normalizeScrollIndex(index + _firstCharIndex);
          }
          index < textLength ? _lcd.write(text[index]) : _lcd.write(_BLANK_CHAR);
        }
      }

      if (hasOverflow && _scrollMode != LCD_SCROLL_AUTO && !hasFocus()) {
        _lcd.createChar(_ELLIPSIS_CHARMAP_LOCATION, _ELLIPSIS_CHARMAP);
        _lcd.setCursor(baseX + _width - 1, baseY + height - 1);
        _lcd.write(_ELLIPSIS_CHARMAP_LOCATION);
      }
    }

    uint8_t getTextLength() const {
      return _text ? strlen(_text) : 0;
    }

    uint8_t stepScrollIndex(uint8_t index, bool forward) const {
      const uint8_t step = getScrollStep();
      const uint8_t length = getScrollLength();

      if (forward) {
        index += step;

        return index < length ? index : 0;
      } else {
        return index >= step ? index - step : length - step;
      }
    }

    uint8_t normalizeScrollIndex(uint8_t index) const {
      const uint8_t textLength = getTextLength();
      index %= getScrollLength();

      return index < textLength ? index : textLength;
    }

    uint8_t getScrollLength() const {
      const uint8_t step = getScrollStep();
      const uint8_t textAreaLength = (getTextLength() + step - 1) / step * step;

      return textAreaLength + step * 2;
    }
};


class LcdHScrollTextView : public LcdScrollableTextView {
  public:
    LcdHScrollTextView(
      ILcd& lcd,
      uint8_t id,
      uint8_t xPosition,
      uint8_t yPosition,
      uint8_t width,
      const char* text,
      LcdScrollMode scrollMode = LCD_SCROLL_FOCUSED,
      uint16_t scrollPeriod = LCD_SCROLL_NORMAL,
      bool isEnabled = true,
      bool isVisible = true
    ) : LcdScrollableTextView(lcd, id, xPosition, yPosition, width, text, scrollMode, scrollPeriod, isEnabled, isVisible) {}

  private:
    uint8_t getScrollStep() const override {
      return 1;
    }
};


class LcdVScrollTextView : public LcdScrollableTextView {
  public:
    LcdVScrollTextView(
      ILcd& lcd,
      uint8_t id,
      uint8_t xPosition,
      uint8_t yPosition,
      uint8_t width,
      uint8_t height,
      const char* text,
      LcdScrollMode scrollMode = LCD_SCROLL_FOCUSED,
      uint16_t scrollPeriod = LCD_SCROLL_NORMAL,
      bool isEnabled = true,
      bool isVisible = true
    ) : LcdScrollableTextView(lcd, id, xPosition, yPosition, width, text, scrollMode, scrollPeriod, isEnabled, isVisible),
        _height(height) {}

    uint8_t getHeight() const override {
      return _height;
    }

    void setHeight(uint8_t height) {
      _height = height;
      notifyDataChanged();
    }

  private:
    uint8_t _height;

    uint8_t getScrollStep() const override {
      return getWidth();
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

  private:
    uint8_t _charmapLocation;
    const uint8_t* _charmap;
    const uint8_t* _selectedCharmap;

    void draw() override {
      LcdView::draw();

      _lcd.createChar(_charmapLocation, isSelected() ? _selectedCharmap : _charmap);
      _lcd.setCursor(getXPosition(), getYPosition());
      _lcd.write(_charmapLocation);
    }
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
    virtual void drawChecked() = 0;

    virtual void drawUnchecked() = 0;

  private:
    const bool (*_getValue)();
    bool _prevValue = false;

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

    uint8_t getWidth() const override {
      return _width;
    }

    void setWidth(uint8_t width) {
      _width = width;
      notifyDataChanged();
    }

    uint8_t getHeight() const override {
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
      uint8_t width,
      uint8_t height,
      void (*onDraw)(ILcd&, LcdView&),
      bool isEnabled = true,
      bool isVisible = true
    ) : LcdPointerSelectableView(lcd, id, xPosition, yPosition, isEnabled, isVisible), 
        _width(width), _height(height), _onDraw(onDraw) {}

    uint8_t getWidth() const override {
      return _width;
    }

    void setWidth(uint8_t width) {
      _width = width;
      notifyDataChanged();
    }

    uint8_t getHeight() const override {
      return _height;
    }

    void setHeight(uint8_t height) {
      _height = height;
      notifyDataChanged();
    }

    void setOnDrawCallback(void (*onDraw)(ILcd&, LcdView&)) {
      _onDraw = onDraw;
      notifyDataChanged();
    }

  private:
    uint8_t _width;
    uint8_t _height;
    void (*_onDraw)(ILcd&, LcdView&);

    void draw() override {
      LcdPointerSelectableView::draw();

      if (_onDraw) {
        _onDraw(_lcd, *this);
      }
    }
};