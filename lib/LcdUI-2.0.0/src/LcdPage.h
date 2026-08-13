#pragma once

#include <Arduino.h>
#include "LcdUtils.h"
#include "ILcd.h"
#include "ILcdNavigation.h"
#include "LcdView.h"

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
      void (*onInit)(LcdPage&, ILcdNavigation*) = nullptr,
      void (*onTick)(LcdPage&, ILcdNavigation*) = nullptr,
      void (*onClose)(LcdPage&, ILcdNavigation*) = nullptr,
      bool isDownArrowVisible = true
    ): _lcd(lcd), _id(id), _pageLayout(pageLayout), _onInit(onInit), _onTick(onTick), _onClose(onClose) {
      setFlag(FLAG_DOWN_ARROW_VISIBLE, isDownArrowVisible);
    }

    void init(ILcdNavigation* navigator = nullptr) {
      _lcd.clear();

      if (_selectedViewId == LCD_NO_ID) {
        selectFirstEnabledView();
        setFlag(FLAG_SELECTED_ROW_INDEX_CHANGED, true);
      }
      
      setFlag(FLAG_INITIALIZED, true);

      if (_onInit) {
        _onInit(*this, navigator);
      }
    }

    void tick(ILcdNavigation* navigator = nullptr) {
      if (!getFlag(FLAG_INITIALIZED)) {
        init(navigator);
      }

      LcdView* selectedView = nullptr;
      const uint8_t windowOffset = getMinWindowOffsetToRowIndex(_selectedRowIndex);

      for (uint8_t r = 0; r < _lcd.getRows(); r++) {
        if (windowOffset != 0 || getFlag(FLAG_DATA_CHANGED)) {
          const uint8_t prevRowIndex = _firstVisibleRowIndex + r;
          if (prevRowIndex < _pageLayout.getSize()) {
            const LcdPageRow* pageRow = _pageLayout.getByIndex(prevRowIndex);
            if (pageRow) {
              for (uint8_t i = 0; i < pageRow->getSize(); i++) {
                LcdView* view = pageRow->getByIndex(i);
                if (view) {
                  view->setYPosition(r);
                  view->clear();
                }
              }
            }
          }
        }

        const uint8_t rowIndex = _firstVisibleRowIndex + windowOffset + r;
        if (rowIndex < _pageLayout.getSize()) {
          const LcdPageRow* pageRow = _pageLayout.getByIndex(rowIndex);
          if (pageRow) {
            for (uint8_t i = 0; i < pageRow->getSize(); i++) {
              LcdView* view = pageRow->getByIndex(i);
              if (view) {
                view->setYPosition(r);

                if (view->getId() == _selectedViewId && !view->isSelected()) {
                  selectedView = view;
                } else if (view->getId() != _selectedViewId) {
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
          }
        }
      }

      if (getFlag(FLAG_DOWN_ARROW_VISIBLE) && (getFlag(FLAG_DATA_CHANGED) || getFlag(FLAG_SELECTED_ROW_INDEX_CHANGED))) {
        if (_firstVisibleRowIndex + windowOffset + _lcd.getRows() < _pageLayout.getSize()) {
          _lcd.createChar(_DOWN_ARROW_CHARMAP_LOCATION, _DOWN_ARROW_CHARMAP);
          _lcd.setCursor(_lcd.getCols() - 1, _lcd.getRows() - 1);
          _lcd.write(_DOWN_ARROW_CHARMAP_LOCATION);
        } else {
          _lcd.setCursor(_lcd.getCols() - 1, _lcd.getRows() - 1);
          _lcd.write(_BLANK_CHAR);
        }
      }

      if (selectedView && selectedView->getId() == _selectedViewId && !selectedView->isSelected()) {
        selectedView->select();
        selectedView->tick();
      }

      if (windowOffset != 0) {
        _firstVisibleRowIndex += windowOffset;
      }
      
      setFlag(FLAG_DATA_CHANGED, false);
      setFlag(FLAG_SELECTED_ROW_INDEX_CHANGED, false);

      if (_onTick) {
        _onTick(*this, navigator);
      }
    }

    void resetState() {
      _firstVisibleRowIndex = 0;
      _selectedRowIndex = 0;;
      _selectedViewIndex = 0;
      _selectedViewId = LCD_NO_ID;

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

    void close(ILcdNavigation* navigator = nullptr, bool saveState = false) {
      if (_onClose) {
        _onClose(*this, navigator);
      }
      
      if (!saveState) {
        resetState();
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

      _lcd.clear();

      setFlag(FLAG_INITIALIZED, false);
      setFlag(FLAG_DATA_CHANGED, false);
      setFlag(FLAG_SELECTED_ROW_INDEX_CHANGED, false);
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

    void nextView() {
      stepView(true);
    }

    void prevView() {
      stepView(false);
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

    bool getDownArrowVisiblity() const {
      return getFlag(FLAG_DOWN_ARROW_VISIBLE);
    }

    void setDownArrowVisibility(bool isVisible) {
      setFlag(FLAG_DOWN_ARROW_VISIBLE, isVisible);
    }

    void setOnInitCallback(void (*onInit)(LcdPage&, ILcdNavigation*)) {
      _onInit = onInit;
    }

    void setOnTickCallback(void (*onTick)(LcdPage&,  ILcdNavigation*)) {
      _onTick = onTick;
    }

    void setOnCloseCallback(void (*onClose)(LcdPage&, ILcdNavigation*)) {
      _onClose = onClose;
    }

  private:
    ILcd& _lcd;
    const uint8_t _id;
    LcdPageLayout& _pageLayout;
    void (*_onInit)(LcdPage&, ILcdNavigation*);
    void (*_onTick)(LcdPage&,  ILcdNavigation*);
    void (*_onClose)(LcdPage&, ILcdNavigation*);

    uint8_t _selectedRowIndex = 0;
    uint8_t _selectedViewIndex = 0;
    uint8_t _selectedViewId = LCD_NO_ID;
    uint8_t _firstVisibleRowIndex = 0;

    uint8_t _flags = 0;

    static constexpr uint8_t FLAG_INITIALIZED                 = 1 << 0;
    static constexpr uint8_t FLAG_DATA_CHANGED                = 1 << 1;
    static constexpr uint8_t FLAG_SELECTED_ROW_INDEX_CHANGED  = 1 << 2;
    static constexpr uint8_t FLAG_DOWN_ARROW_VISIBLE          = 1 << 3;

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

    uint8_t getMinWindowOffsetToRowIndex(uint8_t rowIndex) const {
      uint8_t offset = 0;
      if (rowIndex < _firstVisibleRowIndex) {
        offset = rowIndex - _firstVisibleRowIndex;
      } else if (rowIndex >= _firstVisibleRowIndex + _lcd.getRows()) {
        offset = rowIndex - (_firstVisibleRowIndex + _lcd.getRows() - 1);
      }
      
      return offset;
    }

    void selectViewByIdOrFirstEnabled(uint8_t id = LCD_NO_ID) {
      for (uint8_t r = 0; r < _pageLayout.getSize(); r++) {
        const LcdPageRow* pageRow = _pageLayout.getByIndex(r);
        if (pageRow) {
          for (uint8_t i = 0; i < pageRow->getSize(); i++) {
            const LcdView* view = pageRow->getByIndex(i);
            if (view && view->isEnabled() && (view->getId() == id || id == LCD_NO_ID)) {
              setFlag(FLAG_SELECTED_ROW_INDEX_CHANGED, true);
              _firstVisibleRowIndex = 0;
              _selectedRowIndex = r;
              _selectedViewIndex = i;
              _selectedViewId = view->getId();

              return;
            }
          }
        }
      }
    }

    void stepView(bool dir) {
      const int8_t step = dir ? 1 : -1;
      int8_t r = _selectedRowIndex;
      
      while (r >= 0 && r < _pageLayout.getSize()) {
        const LcdPageRow* pageRow = _pageLayout.getByIndex(r);
        if (pageRow) {
          const uint8_t size = pageRow->getSize();
          const int8_t startViewIndex = (r == _selectedRowIndex ? _selectedViewIndex + step : (dir ? 0 : size - 1));
          const int8_t endViewIndex = dir ? size : -1;

          for (int8_t i = startViewIndex; i != endViewIndex; i += step) {
            const LcdView* view = pageRow->getByIndex(i);
            if (view && view->isEnabled()) {
              setFlag(FLAG_SELECTED_ROW_INDEX_CHANGED, _selectedRowIndex != r);
              _selectedRowIndex = r;
              _selectedViewIndex = i;
              _selectedViewId = view->getId();

              return;
            }
          }
        }

        r += step;
      }
    }
};