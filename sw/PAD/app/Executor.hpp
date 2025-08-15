#ifndef EXECUTOR_HPP
#define EXECUTOR_HPP

#pragma once

#include "pin.hpp"
#include "pid/pid.hpp"
#include "device/io/key-scaner.hpp"

#include "main.h"
#include "constants.h"
#include "shared/shared.hpp"
#include "CommandTx.hpp"
#include "StateRx.hpp"

using namespace wibot;

class Executor : public Thread {
 public:
  Executor(CommandTx& commandTx, StateRx& stateRx)
    : Thread("Executor", Buffer(_stackBuf, sizeof(_stackBuf)), 3, false),
      _commandTx(commandTx),
      _stateRx(stateRx),
      _selPin(GPI_BTN_SEL_GPIO_Port, GPI_BTN_SEL_Pin),
      _escPin(GPI_BTN_ESC_GPIO_Port, GPI_BTN_ESC_Pin),
      _startPin(GPI_BTN_START_GPIO_Port, GPI_BTN_START_Pin),
      _stopPin(GPI_BTN_STOP_GPIO_Port, GPI_BTN_STOP_Pin),
      _releasePin(GPI_BTN_RELEASE_GPIO_Port, GPI_BTN_RELEASE_Pin),
      _incPin(GPI_BTN_INC_GPIO_Port, GPI_BTN_INC_Pin),
      _decPin(GPI_BTN_DEC_GPIO_Port, GPI_BTN_DEC_Pin),
      _leftPin(GPI_BTN_RIGHT_GPIO_Port, GPI_BTN_RIGHT_Pin),
      _rightPin(GPI_BTN_LEFT_GPIO_Port, GPI_BTN_LEFT_Pin),

      _selBtn(_selPin),
      _escBtn(_escPin),
      _startBtn(_startPin),
      _stopBtn(_stopPin),
      _releaseBtn(_releasePin),
      _incBtn(_incPin),
      _decBtn(_decPin),
      _leftBtn(_leftPin),
      _rightBtn(_rightPin) {
    _selPin.config.inverse     = true;
    _escPin.config.inverse     = true;
    _startPin.config.inverse   = true;
    _stopPin.config.inverse    = true;
    _releasePin.config.inverse = true;
    _incPin.config.inverse     = true;
    _decPin.config.inverse     = true;
    _leftPin.config.inverse    = true;
    _rightPin.config.inverse   = true;
  }

  ~Executor();

  void run() override;

  void doKeyAction();

  const AppState& getAppState() const {
    return _state;
  }

 private:
  void updateKeyEvents();

  void updateState();

  void cmdStart();
  void cmdStop();
  void cmdRelease();
  void cmdSettings();

 private:
  uint8_t    _stackBuf[2048] = {0};  // Stack buffer for the threads
  CommandTx& _commandTx;
  StateRx&   _stateRx;

  Pin _selPin;
  Pin _escPin;
  Pin _startPin;
  Pin _stopPin;
  Pin _releasePin;
  Pin _incPin;
  Pin _decPin;
  Pin _leftPin;
  Pin _rightPin;

  KeyScaner _selBtn;
  KeyScaner _escBtn;
  KeyScaner _startBtn;
  KeyScaner _stopBtn;
  KeyScaner _releaseBtn;
  KeyScaner _incBtn;
  KeyScaner _decBtn;
  KeyScaner _leftBtn;
  KeyScaner _rightBtn;

  KeyEvent _selEvent;
  KeyEvent _escEvent;
  KeyEvent _startEvent;
  KeyEvent _stopEvent;
  KeyEvent _releaseEvent;
  KeyEvent _incEvent;
  KeyEvent _decEvent;
  KeyEvent _leftEvent;
  KeyEvent _rightEvent;

 private:
  AppState _state;
};

#endif  //EXECUTOR_HPP