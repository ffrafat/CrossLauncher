#include "MappedInputManager.h"

// CrossLauncher uses fixed button mapping (no user remapping needed)
bool MappedInputManager::mapButton(const Button button, bool (HalGPIO::*fn)(uint8_t) const) const {
  switch (button) {
    case Button::Back:       return (gpio.*fn)(HalGPIO::BTN_BACK);
    case Button::Confirm:    return (gpio.*fn)(HalGPIO::BTN_CONFIRM);
    case Button::Left:       return (gpio.*fn)(HalGPIO::BTN_LEFT);
    case Button::Right:      return (gpio.*fn)(HalGPIO::BTN_RIGHT);
    case Button::Up:         return (gpio.*fn)(HalGPIO::BTN_UP);
    case Button::Down:       return (gpio.*fn)(HalGPIO::BTN_DOWN);
    case Button::Power:      return (gpio.*fn)(HalGPIO::BTN_POWER);
    case Button::PageBack:   return (gpio.*fn)(HalGPIO::BTN_UP);
    case Button::PageForward:return (gpio.*fn)(HalGPIO::BTN_DOWN);
  }
  return false;
}

bool MappedInputManager::wasPressed(const Button button) const { return mapButton(button, &HalGPIO::wasPressed); }

bool MappedInputManager::wasReleased(const Button button) const { return mapButton(button, &HalGPIO::wasReleased); }

bool MappedInputManager::isPressed(const Button button) const { return mapButton(button, &HalGPIO::isPressed); }

bool MappedInputManager::wasAnyPressed() const { return gpio.wasAnyPressed(); }

bool MappedInputManager::wasAnyReleased() const { return gpio.wasAnyReleased(); }

unsigned long MappedInputManager::getHeldTime() const { return gpio.getHeldTime(); }

MappedInputManager::Labels MappedInputManager::mapLabels(const char* back, const char* confirm, const char* previous,
                                                         const char* next) const {
  // Fixed hardware mapping: BTN_BACK=btn1, BTN_CONFIRM=btn2, BTN_LEFT=btn3, BTN_RIGHT=btn4
  return {back, confirm, previous, next};
}

int MappedInputManager::getPressedFrontButton() const {
  // Scan the raw front buttons in hardware order.
  // This bypasses remapping so the remap activity can capture physical presses.
  if (gpio.wasPressed(HalGPIO::BTN_BACK)) {
    return HalGPIO::BTN_BACK;
  }
  if (gpio.wasPressed(HalGPIO::BTN_CONFIRM)) {
    return HalGPIO::BTN_CONFIRM;
  }
  if (gpio.wasPressed(HalGPIO::BTN_LEFT)) {
    return HalGPIO::BTN_LEFT;
  }
  if (gpio.wasPressed(HalGPIO::BTN_RIGHT)) {
    return HalGPIO::BTN_RIGHT;
  }
  return -1;
}