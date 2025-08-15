#ifndef StateRx_HPP
#define StateRx_HPP

#pragma once

#include "base.hpp"
#include "hal-uart.hpp"
#include "message-stream.hpp"
#include "crc/crc8.hpp"
#include "shared/shared.hpp"

using namespace wibot;
class StateRx : public Thread {
 public:
  StateRx(Uart& uart);
  ~StateRx();

  const ReportedState& getReportedState() const {
    return _reportedState;
  }

  uint32_t getReportParseErrorCount() const {
    return _reportParseErrorCount;
  };

 protected:
  void run() override;

 private:
  uint8_t       _stackBuf[2048];
  uint8_t       _rxBuffer[32];
  Uart&         _uart;
  MessageStream _stream;

  Crc8Validator _crc;

  uint32_t _reportParseErrorCount;

  ReportedState _reportedState;
};

#endif  //StateRx_HPP