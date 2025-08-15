#include "CommandRx.hpp"

#include "logger.hpp"
LOGGER("Comm")

static constexpr MessageLengthSchemaDefinition cmdSchemas[1] = {{
  .command = {kCommandStart},
  .length =
    {
      .mode  = MessageLengthSchemaMode::kFixedLength,
      .fixed = {.length = 2 + 1},
    },
}};

static constexpr MessageSchema schema = {
  .prefix            = {kFramePrefix},
  .prefixSize        = 1,
  .commandSize       = DataWidth::k8Bits,
  .lengthSchemas     = const_cast<MessageLengthSchemaDefinition*>(cmdSchemas),
  .lengthSchemaCount = 1,
  .defaultLength{
    .mode  = MessageLengthSchemaMode::kFixedLength,
    .fixed = {.length = 0},
  },
  .alterDataSize = DataWidth::kNone,
  .crcSize       = DataWidth::k8Bits,
  .crcRange =
    kMessageSchemaRangeCmd | kMessageSchemaRangePrefix | kMessageSchemaRangeLength | kMessageSchemaRangeContent,
  // .suffix = nullptr,
  .suffixSize = 0,
};

CommandRx::CommandRx(Uart& uart, Executor& executor, bool isBt)
  : Thread("cmdrx", Buffer(_stackBuf, sizeof(_stackBuf)), 3, false),
    _uart(uart),
    _stream(_uart, Buffer(_rxBuffer, sizeof(_rxBuffer)), schema),
    _crc(Crc8Validator::CRC8_CCITT),
    _executor(executor),
    _btStaPin(GPI_BT_STA_GPIO_Port, GPI_BT_STA_Pin),
    _isBt(isBt),
    _commandParseErrorCount(0) {
  _btStaPin.config.inverse      = true;  // Inverse the status pin
  _btStaPin.config.debounceTime = 10;    // 50ms debounce
};

CommandRx::~CommandRx() {
}

void CommandRx::run() {
  _stream.open();
  uint8_t      buf[16] = {0};
  MessageFrame frame({(uint8_t*)&buf, 10});

  while (true) {
    Result pRst = _stream.readSync(frame, TIMEOUT_FOREVER);

    if (_isBt) {
      if (_btStaPin.read() == PinStatus::kReset) {
        continue;
      }
    } else {
      if (_btStaPin.read() == PinStatus::kSet) {
        continue;
      }
    }

    if (pRst == Result::kOk) {
      bool crcOk = false;
      _crc.reset();
      auto cmd = frame.getCommand().data[0];
      if (cmd == kCommandStart) {
        _crc.calculate((uint8_t*)&buf, 5);
        crcOk = _crc.validate(&buf[5]);
      } else {
        _crc.calculate((uint8_t*)&buf, 2);
        crcOk = _crc.validate(&buf[2]);
      }

      if (crcOk) {
        switch (cmd) {
          case kCommandStart: {
            auto pressure   = frame.getContent().getUint16(0, Endian::kBig);  // read target pressure
            auto speedLevel = frame.getContent().getUint8(2);
            _executor.startPress(speedLevel, pressure);
          }

          break;
          case kCommandStop:
            _executor.stopPress();
            break;
          case kCommandRelease:
            _executor.releasePress();
            break;
          case kCommandDown:
            //TODO:
            break;
          case kCommandUp:
            //TODO:
            break;
          case kCommandClearAlarm:
            _executor.clearAlarm();
            break;
          case kCommandCalibrate:
            //TODO:
            break;
          default:
            LOG_W("%s Unknown command received: %02X", _uart.getName(), frame.getCommand().data[0]);
        }
        continue;  // clear command byte
      }
    }
    _commandParseErrorCount++;
  }
}
