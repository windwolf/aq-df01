#ifndef CommandTx_HPP
#define CommandTx_HPP

#pragma once

#include "base.hpp"
#include "hal-uart.hpp"
#include "message-stream.hpp"
#include "crc/crc8.hpp"
#include "shared/shared.hpp"

using namespace wibot;
class CommandTx : public Thread {
 public:
  CommandTx(Uart& uart);
  ~CommandTx();

  void sendCommandStart(uint16_t targetPressure, uint8_t speedLevel);
  void sendCommandStop();
  void sendCommandRelease();
  void sendCommandClearAlarm();

 protected:
  void run() override;

 private:
  uint8_t       _stackBuf[2048];
  Uart&         _cmdUart;
  Crc8Validator _crc;
  WaitHandler   _waitHandler;

  uint8_t  _pendingCommand;
  uint16_t _targetPressure;    // Target pressure in kg
  uint8_t  _targetSpeedLevel;  // Speed level: 0: 30
};

#endif  //CommandTx