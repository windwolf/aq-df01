
#ifndef DISPLAY_HPP
#define DISPLAY_HPP

#pragma once

#include "device/display/Tm1652.hpp"
#include "shared/shared.hpp"
#include "Executor.hpp"

class Display : public Thread {
 public:
  Display(Uart& uart, Executor& executor)
    : Thread("Display", Buffer(_stackBuf, sizeof(_stackBuf)), 2, false), _tm1652(uart), _executor(executor) {
  }
  ~Display();

 protected:
  void run() override;
  void setup();

 private:
  void updateDisplay();
  void displayErrorcode(AppState& state);
  void refreshDisplay();

  void    updateStaDigit(uint32_t tick);
  void    displayPressureDigits(uint32_t tick, uint16_t pressure, int8_t blinkDigit);
  void    displayErrorcode(uint16_t errorCode);
  uint8_t getDigit(uint8_t value) const;

 private:
  uint8_t     _stackBuf[2048];
  Tm1652      _tm1652;
  Executor&   _executor;
  WaitHandler _waitHandler;
  uint8_t     _displayData[5] = {0};  // Buffer for display data
};

#endif  //DISPLAY_HPP