#include "StateTx.hpp"

#include "logger.hpp"
LOGGER("StateTx")

StateTx::~StateTx() {
}

void StateTx::run() {
  Result rst = Result::kOk;
  BUFFER(frame, 11);
  while (true) {
    // 获取当前压力
    uint16_t pressure = _executor.getPressure();
    auto     status   = _executor.getStatus();
    frame.setUint8(0, kFramePrefix);
    frame.setUint8(1, kReportStatus);  // Report status command
    frame.setUint8(2, status);
    frame.setUint8(3, _executor.getSpeedLevel());
    frame.setUint16(4, _executor.getTargetPressure(), Endian::kBig);
    frame.setUint16(6, pressure, Endian::kBig);
    if (status == kExecutorStateError) {
      frame.setUint16(8, _executor.getErrorCode());
    } else {
      frame.setUint16(8, 0);  // No error code
    }
    // 计算CRC并发送
    _crc.reset();
    _crc.calculate(frame.data, frame.size - 1);  // 不包括CRC字节
    uint8_t crc = _crc.get();
    frame.setUint8(10, crc);  // 设置CRC字节
    _waitHandler.reset();
    rst = _cmdUart.write(frame.data, frame.size, _waitHandler);

    Thread::sleep(50);  // 每秒最多发送50次状态信息

    if (rst != Result::kOk) {
      _stateReportErrorCount++;
      continue;
    }
    // 等待发送完成
    rst = _waitHandler.wait(1000);
    if (rst != Result::kOk) {
      _stateReportErrorCount++;
    }
  }
}

void StateTx::setup() {
  Thread::sleep(500);
  // // 初始化蓝牙AT引脚
  // _btAtPin.write(PinStatus::kSet);
  // Thread::sleep(100);
  // const char atCmd[15] = {'A', 'T', '+', 'N', 'A', 'M', 'E', '=', 'A', 'Q', '-', 'D', 'F', '0', '1'};
  // _waitHandler.reset();
  // auto rst = _cmdUart.write((void*)atCmd, sizeof(atCmd), _waitHandler);
  // if (rst != Result::kOk) {
  //     LOG_E("Failed to send AT command");
  //     return;
  // }
  // rst = _waitHandler.wait(500);
  // Thread::sleep(100);
  _btAtPin.write(PinStatus::kReset);
}
