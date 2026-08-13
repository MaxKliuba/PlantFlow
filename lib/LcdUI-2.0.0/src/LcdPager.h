#pragma once

#include <Arduino.h>
#include "LcdUtils.h"
#include "ILcdNavigation.h"
#include "LcdPage.h"

template<size_t S = 0>
class LcdPager : public ILcdNavigation {
  public:
    template<size_t N>
    explicit LcdPager(LcdPage* (&pages)[N]) : _pages(pages), _size(N) {}

    void init() {
      if (!getFlag(FLAG_SAVE_STATE) || !_currentPage) {
        _currentPage =  (_pages && _size > 0) ? _pages[0] : nullptr;
        _pendingPage = nullptr;

        _backStackSize = 0;
        _backStackHead = 0;
      }

      setFlag(FLAG_INITIALIZED, true);
      setFlag(FLAG_DATA_CHANGED, false);
      setFlag(FLAG_SAVE_STATE, false);
    }

    void tick() {
      if (!getFlag(FLAG_INITIALIZED)) {
        init();
      }

      if (!_currentPage) {
        return;
      }

      if (_pendingPage && _pendingPage != _currentPage) {
        _currentPage->close(this, getFlag(FLAG_SAVE_STATE));

        _currentPage = _pendingPage;
        _pendingPage = nullptr;

        setFlag(FLAG_DATA_CHANGED, false);
        setFlag(FLAG_SAVE_STATE, false);
      } else if (getFlag(FLAG_DATA_CHANGED)) {
        _currentPage->close(this);
        
        setFlag(FLAG_DATA_CHANGED, false);
        setFlag(FLAG_SAVE_STATE, false);
      }
          
      _currentPage->tick(this);
    }

    void close(bool saveState = false) {     
      if (_currentPage) {
        _currentPage->close(this, saveState);
      }
      
      if (!saveState) {
        _currentPage = nullptr;
        _pendingPage = nullptr;

        _backStackSize = 0;
        _backStackHead = 0;
      }

      setFlag(FLAG_INITIALIZED, false);
      setFlag(FLAG_DATA_CHANGED, false);
      setFlag(FLAG_SAVE_STATE, saveState);
    }

    void notifyDataChanged() {
      setFlag(FLAG_DATA_CHANGED, true);
    }

    uint8_t getCurrentPageId() const {
      return _currentPage ? _currentPage->getId() : LCD_NO_ID;
    }

  private:
    LcdPage* const* _pages;
    const uint8_t _size;
    uint8_t _backStack[S ? S : 1];

    LcdPage* _currentPage = nullptr;
    LcdPage* _pendingPage = nullptr;
    uint8_t _backStackSize = 0;
    uint8_t _backStackHead = 0;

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

    bool doNavigateTo(uint8_t pageId, bool saveState) override {
      if (_currentPage && pageId == _currentPage->getId()) {
        return false;
      }

      LcdPage* page = findPageById(pageId);
      if (!page) {
        return false;
      }

      if (_currentPage) {
        pushToBackStack(_currentPage->getId());
      }

      return setPendingPageWithState(page, saveState);
    }

    bool doNavigateBackTo(uint8_t pageId) override {
      if (_currentPage && pageId == _currentPage->getId()) {
        return false;
      }

      LcdPage* page = findPageById(pageId);
      if (!page) {
        return false;
      }

      uint8_t poppedPageId;
      while (popFromBackStack(poppedPageId)) {
        if (poppedPageId == pageId) {
          return setPendingPageWithState(page, false);
        }

        resetPageState(poppedPageId);
      }

      return setPendingPageWithState(page, false);
    }

    bool doNavigateBack() override {
      uint8_t poppedPageId;
      if (!popFromBackStack(poppedPageId)) {
        return false;
      }

      LcdPage* poppedPage = findPageById(poppedPageId);
      if (!poppedPage) {
        return false;
      }

      return setPendingPageWithState(poppedPage, false);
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

    void resetPageState(uint8_t pageId) {
      LcdPage* page = findPageById(pageId);
      if (page) {
        page->resetState();
      }
    }

    bool setPendingPageWithState(LcdPage* page, bool saveState) {
      if (!page) {
        return false;
      }

      _pendingPage = page;
      setFlag(FLAG_SAVE_STATE, saveState);

      return true;
    }

    bool pushToBackStack(uint8_t pageId) {
      if (S == 0) {
        return false;
      }

      if (_backStackSize < S) {
        const uint8_t index = (_backStackHead + _backStackSize) % S;
        _backStack[index] = pageId;
        ++_backStackSize;
      } else {
        _backStack[_backStackHead] = pageId;
        _backStackHead = (_backStackHead + 1) % S;
      }

      return true;
    }

    bool popFromBackStack(uint8_t& pageId) {
      if (S == 0) {
        return false;
      }

      if (_backStackSize == 0) {
        return false;
      }

      const uint8_t index = (_backStackHead + _backStackSize - 1) % S;
      pageId = _backStack[index];
      --_backStackSize;

      return true;
    }
};