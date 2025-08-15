#ifndef STATETX_HPP
#define STATETX_HPP

#pragma once

#include "os.hpp"
#include "Executor.hpp"
#include "shared/shared.hpp"
#include "crc/crc8.hpp"

using namespace wibot;

class StateTx : public Thread {
 public:
  StateTx(Uart& cmdUart, Executor& executor, PressureSensor& pressureSensor)
    : Thread("StateTx", Buffer(_stackBuf, sizeof(_stackBuf)), 3, false),
      _cmdUart(cmdUart),
      _executor(executor),
      _pressureSensor(pressureSensor),
      _btAtPin(GPO_BT_ATEN_GPIO_Port, GPO_BT_ATEN_Pin),
      
      _btResetPin(GPI_CLRBT_GPIO_Port, GPI_CLRBT_Pin),
      _crc(Crc8Validator::CRC8_CCITT) {
        // Constructor implementation
      };
  ~StateTx();

  void setup();

 protected:
  void run() override;

 private:
 private:
  uint8_t         _stackBuf[2048] = {0};  // Stack buffer for the thread
  Uart&           _cmdUart;
  Executor&       _executor;
  PressureSensor& _pressureSensor;
  Pin             _btAtPin;
  Pin             _btResetPin;
  Crc8Validator _crc;

  WaitHandler _waitHandler;

  uint32_t _stateReportErrorCount = 0;  // Error count for state report
};

#endif  //STATETX_HPP