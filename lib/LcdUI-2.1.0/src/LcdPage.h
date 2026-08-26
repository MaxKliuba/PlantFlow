#pragma once

#include <Arduino.h>
#include "LcdUtils.h"
#include "ILcd.h"
#include "LcdView.h"
#include "LcdNavigator.h"

class LcdPageRow {
  public:
    template<size_t N>
    explicit LcdPageRow(LcdView* (&views)[N]) : _views(views), _size(N) {}

    LcdView* getByIndex(uint8_t index) const {
      return (index < _size) ? _views[index] : nullptr;
    }

    uint8_t getSize() const {
      return _size;
    }

  private:
    LcdView* const* _views;
    const uint8_t _size;
};


class LcdPageLayout {
  public:
    template<size_t N>
    explicit LcdPageLayout(LcdPageRow (&rows)[N]) : _rows(rows), _size(N) {}

    LcdPageRow* getByIndex(uint8_t index) const {
      return (index < _size) ? &_rows[index] : nullptr;
    }

    uint8_t getSize() const {
      return _size;
    }

  private:
    LcdPageRow* _rows;
    const uint8_t _size;
};


class LcdPage {
  public:
    LcdPage(
      ILcd& lcd,
      uint8_t id,
      LcdPageLayout& pageLayout,
      void (*onInit)(LcdPage&, LcdNavigator*) = nullptr,
      void (*onTick)(LcdPage&, LcdNavigator*) = nullptr,
      void (*onClose)(LcdPage&, LcdNavigator*) = nullptr,
      bool withScrollbar = true
    ): _lcd(lcd), _id(id), _pageLayout(pageLayout), _onInit(onInit), _onTick(onTick), _onClose(onClose) {
      setFlag(FLAG_WITH_SCROLLBAR, withScrollbar);
    }

    void tick(LcdNavigator* navigator = nullptr) {
      if (!getFlag(FLAG_INITIALIZED)) {
        init(navigator);
      }

      const int8_t scrollOffset = calculateScrollOffset(_selectedRowIndex, _firstVisibleRowIndex);
      const bool shouldScroll = scrollOffset != 0;

      if (shouldScroll || getFlag(FLAG_DATA_CHANGED)) {
        clearRowsFromIndex(_firstVisibleRowIndex);
        _firstVisibleRowIndex += scrollOffset;
      }
      tickScrollbar(_firstVisibleRowIndex, shouldScroll);
      tickRowsFromIndex(_firstVisibleRowIndex);

      setFlag(FLAG_DATA_CHANGED, false);

      if (_onTick) {
        _onTick(*this, navigator);
      }
    }

    void resetState() {
      _selectedRowIndex = 0;
      _selectedViewIndex = 0;
      _selectedViewId = LCD_NO_ID;
      _firstVisibleRowIndex = 0;

      for (uint8_t r = 0; r < _pageLayout.getSize(); r++) {
        const LcdPageRow* pageRow = _pageLayout.getByIndex(r);
        if (pageRow) {
          for (uint8_t i = 0; i < pageRow->getSize(); i++) {
            LcdView* view = pageRow->getByIndex(i);
            if (view) {
              view->resetState();
            }
          }
        }
      }
    }

    void close(LcdNavigator* navigator = nullptr, bool saveState = false) {
      if (_onClose) {
        _onClose(*this, navigator);
      }

      for (uint8_t r = 0; r < _pageLayout.getSize(); r++) {
        const LcdPageRow* pageRow = _pageLayout.getByIndex(r);
        if (pageRow) {
          for (uint8_t i = 0; i < pageRow->getSize(); i++) {
            LcdView* view = pageRow->getByIndex(i);
            if (view) {
              view->close(saveState);
            }
          }
        }
      }

      if (!saveState) {
        resetState();
      }

      _lcd.clear();

      setFlag(FLAG_INITIALIZED, false);
      setFlag(FLAG_SCROLLBAR_INITIALIZED, false);
      setFlag(FLAG_DATA_CHANGED, false);
    }

    void selectViewById(uint8_t viewId) {
      if (_selectedViewId == viewId) {
        return;
      }

      selectViewByIdOrFirstEnabled(viewId);
    }

    void selectFirstEnabledView() {
      selectViewByIdOrFirstEnabled();
    }

    void selectNextView() {
      stepView(_selectedRowIndex, _selectedViewIndex, true);
    }

    void selectPreviousView() {
      stepView(_selectedRowIndex, _selectedViewIndex, false);
    }

    void notifyDataChanged() {
      setFlag(FLAG_DATA_CHANGED, true);
    }

    uint8_t getId() const {
      return _id;
    }

    uint8_t getSelectedViewId() const {
      return _selectedViewId;
    }

    void setOnInitCallback(void (*onInit)(LcdPage&, LcdNavigator*)) {
      _onInit = onInit;
    }

    void setOnTickCallback(void (*onTick)(LcdPage&,  LcdNavigator*)) {
      _onTick = onTick;
    }

    void setOnCloseCallback(void (*onClose)(LcdPage&, LcdNavigator*)) {
      _onClose = onClose;
    }

  private:
    ILcd& _lcd;
    const uint8_t _id;
    LcdPageLayout& _pageLayout;
    void (*_onInit)(LcdPage&, LcdNavigator*);
    void (*_onTick)(LcdPage&,  LcdNavigator*);
    void (*_onClose)(LcdPage&, LcdNavigator*);

    uint8_t _selectedRowIndex = 0;
    uint8_t _selectedViewIndex = 0;
    uint8_t _selectedViewId = LCD_NO_ID;
    uint8_t _firstVisibleRowIndex = 0;

    uint8_t _flags = 0;

    static constexpr uint8_t FLAG_WITH_SCROLLBAR        = 1 << 0;
    static constexpr uint8_t FLAG_INITIALIZED           = 1 << 1;
    static constexpr uint8_t FLAG_SCROLLBAR_INITIALIZED = 1 << 2;
    static constexpr uint8_t FLAG_DATA_CHANGED          = 1 << 3;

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

    void init(LcdNavigator* navigator = nullptr) {
      _lcd.clear();

      if (_selectedViewId == LCD_NO_ID) {
        selectFirstEnabledView();
      }
      
      setFlag(FLAG_INITIALIZED, true);
      setFlag(FLAG_SCROLLBAR_INITIALIZED, false);
      setFlag(FLAG_DATA_CHANGED, false);

      if (_onInit) {
        _onInit(*this, navigator);
      }
    }

    int8_t calculateScrollOffset(uint8_t targetRowIndex, uint8_t firstVisibleRowIndex) const {
      if (targetRowIndex < firstVisibleRowIndex) {
        return targetRowIndex - firstVisibleRowIndex;
      }

      const uint8_t lastVisibleRowIndex = firstVisibleRowIndex + _lcd.getRows() - 1;
      if (targetRowIndex > lastVisibleRowIndex) {
        return targetRowIndex - lastVisibleRowIndex;
      }

      return 0;
    }

    void clearRowsFromIndex(uint8_t startRowIndex) {
      for (uint8_t r = 0; r < _lcd.getRows(); r++) {
        const LcdPageRow* pageRow = _pageLayout.getByIndex(startRowIndex + r);
        if (!pageRow) {
          continue;
        }
            
        for (uint8_t i = 0; i < pageRow->getSize(); i++) {
          LcdView* view = pageRow->getByIndex(i);
          if (!view) {
            continue;
          }

          view->setYPosition(r);
          view->clear();
        }
      }
    }

    void tickScrollbar(uint8_t firstVisibleRowIndex, bool shouldScroll) {
      const bool shouldRedraw = getFlag(FLAG_WITH_SCROLLBAR) && 
                                (!getFlag(FLAG_SCROLLBAR_INITIALIZED) || getFlag(FLAG_DATA_CHANGED) || shouldScroll);
      if (!shouldRedraw) {
        return;
      }

      const uint8_t x = _lcd.getCols() - 1;
      const uint8_t yUp = 0;
      const uint8_t yDown = _lcd.getRows() - 1;

      const bool hasMoreRowsAbove = firstVisibleRowIndex > 0;
      if (hasMoreRowsAbove) {
        _lcd.setCursor(x, yUp);
        _lcd.write(_UP_ARROW_CHAR);
      } else {
        _lcd.setCursor(x, yUp);
        _lcd.write(_BLANK_CHAR);
      }

      const bool hasMoreRowsBelow = firstVisibleRowIndex + _lcd.getRows() < _pageLayout.getSize();
      if (hasMoreRowsBelow) {
        _lcd.createChar(_DOWN_ARROW_CHARMAP_LOCATION, _DOWN_ARROW_CHARMAP);
        _lcd.setCursor(x, yDown);
        _lcd.write(_DOWN_ARROW_CHARMAP_LOCATION);
      } else {
        _lcd.setCursor(x, yDown);
        _lcd.write(_BLANK_CHAR);
      }

      setFlag(FLAG_SCROLLBAR_INITIALIZED, true);
    }

    void tickRowsFromIndex(uint8_t startRowIndex) {
      LcdView* selectedView = nullptr;

      for (uint8_t r = 0; r < _lcd.getRows(); r++) {
        const LcdPageRow* pageRow = _pageLayout.getByIndex(startRowIndex + r);
        if (!pageRow) {
          continue;
        }

        for (uint8_t i = 0; i < pageRow->getSize(); i++) {
          LcdView* view = pageRow->getByIndex(i);
          if (!view) {
            continue;
          }

          view->setYPosition(r);

          if (view->getId() == _selectedViewId) {
            selectedView = view;
          } else {
            if (view->isSelected()) {
              view->unselect();
            }

            if (view->isEditing()) {
              view->endEditing();
            }
          }

          view->tick();
        }
      }

      const bool shouldSelectView = selectedView && !selectedView->isSelected();
      if (shouldSelectView) {
        selectedView->select();
        selectedView->tick();
      }
    }

    void selectViewByIdOrFirstEnabled(uint8_t viewId = LCD_NO_ID) {
      for (uint8_t r = 0; r < _pageLayout.getSize(); r++) {
        const LcdPageRow* pageRow = _pageLayout.getByIndex(r);
        if (!pageRow) {
          continue;
        }

        for (uint8_t i = 0; i < pageRow->getSize(); i++) {
          const LcdView* view = pageRow->getByIndex(i);
          if (view && view->isEnabled() && (view->getId() == viewId || viewId == LCD_NO_ID)) {
            selectView(r, i, view->getId());

            return;
          }
        }
      }
    }

    void stepView(uint8_t initialRowIndex, uint8_t initialViewIndex, bool forward) {
      const int8_t step = forward ? 1 : -1;

      for (int8_t r = initialRowIndex; r >= 0 && r < _pageLayout.getSize(); r += step) {
        const LcdPageRow* pageRow = _pageLayout.getByIndex(r);
        if (!pageRow || pageRow->getSize() == 0) {
          continue;
        }

        const uint8_t edgeViewIndex = forward ? 0 : pageRow->getSize() - 1;
        const uint8_t startViewIndex = r == initialRowIndex ? initialViewIndex + step : edgeViewIndex;
        for (int8_t i = startViewIndex; i >= 0 && i < pageRow->getSize(); i += step) {
          const LcdView* view = pageRow->getByIndex(i);
          if (view && view->isEnabled()) {
            selectView(r, i, view->getId());

            return;
          }
        }
      }
    }

    void selectView(uint8_t rowIndex, uint8_t viewIndex, uint8_t viewId) {
      _selectedRowIndex = rowIndex;
      _selectedViewIndex = viewIndex;
      _selectedViewId = viewId;
    }
};