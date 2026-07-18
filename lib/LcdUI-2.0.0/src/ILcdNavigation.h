#pragma once

#include <Arduino.h>
#include "LcdUtils.h"

class ILcdNavigation {
  public:
    virtual ~ILcdNavigation() = default;
    
    virtual bool navigateTo(uint8_t pageId, uintptr_t argument = LCD_NO_ARG, bool saveState = true) = 0;

    virtual bool navigateBack(uintptr_t argument = LCD_NO_ARG) = 0;

    virtual uintptr_t getArgument() const = 0;

    template<typename T>
    T getArgumentAs() const {
        return static_cast<T>(getArgument());
    }

    template<typename T>
    T* getArgumentAsPointer() const {
        return reinterpret_cast<T*>(getArgument());
    }

    bool hasArgument() const {
      return getArgument() != LCD_NO_ARG;
    }

    template<typename T>
    static uintptr_t asArgument(T value) {
        return static_cast<uintptr_t>(value);
    }

    template<typename T>
    static uintptr_t asArgument(T* ptr) {
        return reinterpret_cast<uintptr_t>(ptr);
    }
};