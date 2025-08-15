#include "StateRx.hpp"
#include "device/display/Tm1652.hpp"

#include "logger.hpp"
LOGGER("StateRx")

static constexpr MessageSchema schema = {
  .prefix            = {kFramePrefix},
  .prefixSize        = 1,
  .commandSize       = DataWidth::k8Bits,
  .lengthSchemas     = nullptr,
  .lengthSchemaCount = 0,
  .defaultLength{
    .mode  = MessageLengthSchemaMode::kFixedLength,
    .fixed = {.length = 8},
  },
  .alterDataSize = DataWidth::kNone,
  .crcSize       = DataWidth::k8Bits,
  .crcRange =
    kMessageSchemaRangeCmd | kMessageSchemaRangePrefix | kMessageSchemaRangeLength | kMessageSchemaRangeContent,
  // .suffix = nullptr,
  .suffixSize = 0,
};

StateRx::StateRx(Uart& uart)
  : Thread("starx", Buffer(_stackBuf, sizeof(_stackBuf)), 3, false),
    _uart(uart),
    _stream(_uart, Buffer(_rxBuffer, sizeof(_rxBuffer)), schema),
    _crc(Crc8Validator::CRC8_CCITT) {};

StateRx::~StateRx() {
}

void StateRx::run() {
  _stream.open();
  uint8_t      buf[11] = {0};
  MessageFrame frame({(uint8_t*)&buf, 11});

  while (true) {
    Result pRst = _stream.readSync(frame, TIMEOUT_FOREVER);
    if (pRst == Result::kNoResource) {
      continue;
    }
    if (pRst != Result::kOk) {
      _reportParseErrorCount++;
      LOG_E("Failed to read message");
      continue;
    }

    auto cmd = frame.getCommand().data[0];
    if (cmd != kReportStatus) {
      _reportParseErrorCount++;
      LOG_E("Invalid command: %02X", cmd);
      continue;
    }

    bool crcOk = false;
    _crc.reset();
    _crc.calculate(buf, 10);
    crcOk = _crc.validate(&buf[10]);
    if (!crcOk) {
      LOG_E("CRC check failed");
      _reportParseErrorCount++;
      continue;
    }

    auto cnt = frame.getContent();

    _reportedState.status          = cnt.getUint8(0);
    _reportedState.speedLevel      = cnt.getUint8(1);
    _reportedState.targetPressure  = cnt.getUint16(2, Endian::kBig);
    _reportedState.currentPressure = cnt.getUint16(4, Endian::kBig);
    _reportedState.errorCode       = cnt.getUint16(6, Endian::kBig);
  }
  _reportParseErrorCount++;
}
