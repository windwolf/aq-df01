#ifndef CommandRx_HPP
#define CommandRx_HPP

#pragma once

#include "base.hpp"
#include "hal-uart.hpp"
#include "message-stream.hpp"
#include "crc/crc8.hpp"
#include "shared/shared.hpp"
#include "Executor.hpp"

using namespace wibot;
class CommandRx : public Thread {
 public:
  CommandRx(Uart& uart, Executor& executor, bool isBt);
  ~CommandRx();

 protected:
  void run() override;

  uint32_t getCommandParseErrorCount() const {
    return _commandParseErrorCount;
  };

 private:
  uint8_t       _stackBuf[2048];
  uint8_t       _rxBuffer[16];
  Uart&         _uart;
  MessageStream _stream;

  Crc8Validator _crc;

  Executor& _executor;

  Pin  _btStaPin = Pin(GPI_BT_STA_GPIO_Port, GPI_BT_STA_Pin);
  bool _isBt;

  uint32_t _commandParseErrorCount;
};

#endif  //CommandRx_HPP