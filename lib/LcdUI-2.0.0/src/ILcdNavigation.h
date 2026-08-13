#pragma once

#include <Arduino.h>
#include "LcdUtils.h"

class ILcdNavigation {
  public:
    virtual ~ILcdNavigation() = default;

    bool navigateTo(uint8_t pageId, bool saveState = true) {
      return navigateTo(pageId, LCD_NO_ARG, saveState);
    }

    template <typename T>
    bool navigateTo(uint8_t pageId, T argument, bool saveState = true) {
      if (!doNavigateTo(pageId, saveState)) {
        return false;
      }

      _argument = asArgument(argument);

      return true;
    }

    bool navigateBackTo(uint8_t pageId) {
      return navigateBackTo(pageId, LCD_NO_ARG);
    }

    template <typename T>
    bool navigateBackTo(uint8_t pageId, T argument) {
      if (!doNavigateBackTo(pageId)) {
        return false;
      }

      _argument = asArgument(argument);

      return true;
    }

    bool navigateBack() {
      return navigateBack(LCD_NO_ARG);
    }

    template <typename T>
    bool navigateBack(T argument) {
      if (!doNavigateBack()) {
        return false;
      }

      _argument = asArgument(argument);

      return true;
    }

    bool hasArgument() const {
      return _argument != LCD_NO_ARG;
    }

    template <typename T>
    T getArgumentAs() const {
      return static_cast<T>(_argument);
    }

    template <typename T>
    T* getArgumentAsPtrTo() const {
      return reinterpret_cast<T*>(_argument);
    }

  protected:
    virtual bool doNavigateTo(uint8_t pageId, bool saveState) = 0;

    virtual bool doNavigateBackTo(uint8_t pageId) = 0;

    virtual bool doNavigateBack() = 0;

  private:
    uintptr_t _argument = LCD_NO_ARG;

    template <typename T>
    static uintptr_t asArgument(T value) {
      return static_cast<uintptr_t>(value);
    }

    template <typename T>
    static uintptr_t asArgument(T* ptr) {
      return reinterpret_cast<uintptr_t>(ptr);
    }
};