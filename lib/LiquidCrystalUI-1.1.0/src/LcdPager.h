/*
 * LiquidCrystalUI - Library
 * https://github.com/MaxKliuba/LiquidCrystalUI
 * by MaxClub Technology, 2022
 */

#pragma once

#include "ILcdNavigation.h"
#include "LcdUtils.h"
#include "LcdPage.h"

class LcdPager : public ILcdNavigation {
  public:
    template<size_t N>
    explicit LcdPager(LcdPage* (&pages)[N]) : _pages(pages), _size(N) {}

    void navigateTo(uint8_t pageId, bool saveState) override {
      LcdPage* page = findPageById(pageId);
      if (page) {
        _pendingPage = page;
        setFlag(FLAG_SAVE_STATE, saveState);
      }
    }

    void tick() {
      if (!getFlag(FLAG_INITIALIZED)) {
        init();
      }

      if (!_currentPage) {
        return;
      }

      if (_pendingPage && _pendingPage != _currentPage) {
        _currentPage->close(getFlag(FLAG_SAVE_STATE));

        _currentPage = _pendingPage;
        _pendingPage = nullptr;

        setFlag(FLAG_DATA_CHANGED, false);
        setFlag(FLAG_SAVE_STATE, false);
      } else if (getFlag(FLAG_DATA_CHANGED)) {
        _currentPage->close();
        
        setFlag(FLAG_DATA_CHANGED, false);
        setFlag(FLAG_SAVE_STATE, false);
      }
          
      _currentPage->tick(this);
    }

    void init() {     
      _currentPage = _pages && _size > 0 ? _pages[0] : nullptr;
      _pendingPage = nullptr;

      setFlag(FLAG_INITIALIZED, true);
      setFlag(FLAG_DATA_CHANGED, false);
      setFlag(FLAG_SAVE_STATE, false);
    }

    void close() {     
      if (_currentPage) {
        _currentPage->close();
      }
      
      _currentPage = nullptr;
      _pendingPage = nullptr;

      setFlag(FLAG_INITIALIZED, false);
      setFlag(FLAG_DATA_CHANGED, false);
      setFlag(FLAG_SAVE_STATE, false);
    }

    void notifyDataChanged() {
      setFlag(FLAG_DATA_CHANGED, true);
    }

    uint8_t getCurrentPageId() const {
      return _currentPage ? _currentPage->getId() : LCD_NO_ID;
    }

  private:
    LcdPage** _pages;
    const uint8_t _size;

    LcdPage* _currentPage = nullptr;
    LcdPage* _pendingPage = nullptr;

    uint8_t _flags = 0;

    static constexpr uint8_t FLAG_INITIALIZED   = 1 << 0;
    static constexpr uint8_t FLAG_DATA_CHANGED  = 1 << 1;
    static constexpr uint8_t FLAG_SAVE_STATE    = 1 << 2;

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

    LcdPage* findPageById(uint8_t pageId) const {
      for (uint8_t i = 0; i < _size; i++) {
        LcdPage* page = _pages[i];

        if (page && page->getId() == pageId) {         
          return page;
        }
      }

      return nullptr;
    }
};