#include "CommandTx.hpp"

#include "logger.hpp"
LOGGER("Comm")

CommandTx::CommandTx(Uart& uart)
  : Thread("cmdtx", Buffer(_stackBuf, sizeof(_stackBuf)), 3, false), _cmdUart(uart), _crc(Crc8Validator::CRC8_CCITT) {};

CommandTx::~CommandTx() {
}

void CommandTx::run() {
  Result rst = Result::kOk;
  BUFFER(_txBuffer, 10);
  while (true) {
    rst = Result::kOk;
    _txBuffer.setUint8(0, kFramePrefix);
    auto cmd     = _pendingCommand;
    auto cmdSize = 0;
    _txBuffer.setUint8(1, cmd);
    switch (cmd) {
      case kCommandStart:
        _txBuffer.setUint16(2, _targetPressure, Endian::kBig);
        _txBuffer.setUint8(4, _targetSpeedLevel);
        cmdSize = 3;
        break;
      case kCommandStop:
        cmdSize = 0;
        break;
      case kCommandRelease:
        cmdSize = 0;
        break;
      case kCommandClearAlarm:
        cmdSize = 0;
        break;
      case kCommandNone:
        rst = Result::kNoResource;  // No command to send
        break;

      default:
        rst = Result::kInvalidParameter;
        LOG_E("Unknown command: %02X", cmd);
        break;
    }

    if (rst == Result::kOk) {
      _crc.reset();
      _crc.calculate(_txBuffer.data, cmdSize + 2);
      _txBuffer.setUint8(cmdSize + 2, _crc.get());
      _waitHandler.reset();
      rst = _cmdUart.write(_txBuffer.data, cmdSize + 3, _waitHandler);
    }

    Thread::sleep(50);

    if (rst != Result::kOk) {
      if (rst == Result::kInvalidParameter) {
        LOG_E("Failed to write command");
      }
      rst = _waitHandler.wait(200);
    } else {
      auto waitRst = _waitHandler.wait(200);
      if (waitRst == Result::kTimeout) {
        LOG_E("Command write timeout");
      }
    }
  }
}

void CommandTx::sendCommandStart(uint16_t targetPressure, uint8_t speedLevel) {
  _targetPressure   = targetPressure;
  _targetSpeedLevel = speedLevel;
  _pendingCommand   = kCommandStart;
  LOG_I("Sending command start: Pressure=%d, SpeedLevel=%d", targetPressure, speedLevel);
}

void CommandTx::sendCommandStop() {
  _pendingCommand = kCommandStop;
  LOG_I("Sending command stop");
}

void CommandTx::sendCommandRelease() {
  _pendingCommand = kCommandRelease;
  LOG_I("Sending command release");
}

void CommandTx::sendCommandClearAlarm() {
  _pendingCommand = kCommandClearAlarm;
  LOG_I("Sending command clear alarm");
}
