#include "Display.hpp"

#include "logger.hpp"
LOGGER("display")

constexpr static const uint8_t  DISP_A             = 0b00000001;
constexpr static const uint8_t  DISP_D             = 0b00001000;
// constexpr static const uint8_t  DISP_EF            = 0b00110000;
constexpr static const uint8_t  IDSP_G             = 0b01000000;
constexpr static const uint8_t  DISP_DOT           = 0b10000000;  // Blank display
constexpr static const uint16_t DISP_ERROR         = 0b01111001;  // Maximum pressure scale in kg
constexpr static const uint32_t SETTING_BLINK_TICK = 0x00000200;  // Blink tick for setting mode
constexpr static const uint32_t RUNNING_BLINK_TICK = 0x00000100;  // Blink tick for running mode

#define SET_SETUP()         _displayData[0] |= DISP_DOT
#define REEST_SETUP()       _displayData[0] &= ^DISP_DOT
#define SET_SPEED_LEVEL()   _displayData[0] |= IDSP_G
#define RESET_SPEED_LEVEL() _displayData[0] &= ^IDSP_G
#define SET_RUNING()        _displayData[0] |= DISP_A
#define RESET_RUNING()      _displayData[0] &= ^DISP_A
#define SET_RELEASEING()    _displayData[0] |= DISP_D
#define RESET_RELEASEING()  _displayData[0] &= ^DISP_D

Display::~Display() {
}

void Display::run() {
  setup();
  Thread::sleep(100);
  while (true) {
    updateDisplay();
    refreshDisplay();
    Thread::sleep(100);  // Update display every 100 ms
  }
}

void Display::setup() {
  _waitHandler.reset();
  Result res = _tm1652.setup(15, 7, 0x00, _waitHandler);  // Set brightness, current, and mode
  if (res != Result::kOk) {
    LOG_E("Display setup failed");
    return;
  }
  if (_waitHandler.wait(1000) != Result::kOk) {
    LOG_E("Display wait timeout");
  }
}

void Display::refreshDisplay() {
  _waitHandler.reset();
  Result res = _tm1652.updateDisplay(_displayData, sizeof(_displayData), _waitHandler);
  if (res != Result::kOk) {
    LOG_E("Display update failed");
    return;
  }
  if (_waitHandler.wait(1000) != Result::kOk) {
    LOG_E("Display wait timeout");
  }
}

void Display::updateDisplay() {
  auto tick  = HAL_GetTick();
  auto state = _executor.getAppState();
  switch (state.currentMode) {
    case AppMode::kIdle: {
      uint8_t ef      = 0;
      uint8_t g       = (state.targetSpeedLevel) ? IDSP_G : 0;
      _displayData[0] = ef | g;  // Display idle state
      displayPressureDigits(tick, state.targetPressure, -1);
    } break;
    case AppMode::kRunning: {
      uint8_t ef      = state.currentDisplayMode == AppDisplayMode::kTarget ? DISP_DOT : 0;
      uint8_t g       = (state.deviceStatus.speedLevel) ? IDSP_G : 0;
      uint8_t a       = DISP_A;
      _displayData[0] = ef | ((tick & RUNNING_BLINK_TICK) ? 0 : (g | a));
      displayPressureDigits(tick,
                            (state.currentDisplayMode == AppDisplayMode::kTarget) ? state.targetPressure
                                                                                  : state.deviceStatus.currentPressure,
                            -1);
    } break;
    case AppMode::kReleasing: {
      uint8_t ef      = state.currentDisplayMode == AppDisplayMode::kTarget ? DISP_DOT : 0;
      uint8_t g       = IDSP_G;
      uint8_t d       = DISP_D;
      _displayData[0] = ef | (tick & RUNNING_BLINK_TICK) ? 0 : (g | d);
      displayPressureDigits(tick,
                            (state.currentDisplayMode == AppDisplayMode::kTarget) ? state.targetPressure
                                                                                  : state.deviceStatus.currentPressure,
                            -1);
    } break;
    case AppMode::kSetting: {
      uint8_t ef      = DISP_DOT;  // Enable setting mode effect
      uint8_t g       = (state.settingSpeedLevel) ? IDSP_G : 0;
      _displayData[0] = ((state.settingGrid == 0) && (tick & SETTING_BLINK_TICK)) ? 0 : (ef | g);
      displayPressureDigits(tick, state.settingPressure, state.settingGrid);
    } break;
    case AppMode::kError: {
      _displayData[0] = DISP_ERROR;
      displayErrorcode(state.deviceStatus.errorCode);
    } break;

    default:
      break;
  }
}

// void Display::displayErrorcode(uint16_t errorCode) {
//   _displayData[1] = getDigit((errorCode >> 12) & 0x0F);  // Thousands place
//   _displayData[2] = getDigit((errorCode >> 8) & 0x0F);   // Thousands place
//   _displayData[3] = getDigit((errorCode >> 4) & 0x0F);   // Thousands place
//   _displayData[4] = getDigit((errorCode) & 0x0F);        // Thousands place
// }

void Display::displayErrorcode(uint16_t errorCode) {
  _displayData[1] = getDigit((errorCode / 100) % 10);
  _displayData[2] = getDigit((errorCode / 10) % 10);
  _displayData[3] = getDigit(errorCode % 10);
  _displayData[4] = 0x00;
}

void Display::displayPressureDigits(uint32_t tick, uint16_t pressure, int8_t blinkDigit) {
  _displayData[1] = getDigit((pressure / 1000) % 10);  // Thousands place
  _displayData[2] = getDigit((pressure / 100) % 10);   // Hundreds place
  _displayData[3] = getDigit((pressure / 10) % 10);    // Tens place
  _displayData[4] = getDigit(pressure % 10);           // Units place

  if (blinkDigit > 0 && blinkDigit < 5) {
    if (tick & SETTING_BLINK_TICK) {
      _displayData[blinkDigit] = 0b00000000;
    }
  }
}

uint8_t Display::getDigit(uint8_t value) const {
  if (value == 0) {
    return 0b00111111;
  } else if (value == 1) {
    return 0b00000110;
  } else if (value == 2) {
    return 0b01011011;
  } else if (value == 3) {
    return 0b01001111;
  } else if (value == 4) {
    return 0b01100110;
  } else if (value == 5) {
    return 0b01101101;
  } else if (value == 6) {
    return 0b01111101;
  } else if (value == 7) {
    return 0b00000111;
  } else if (value == 8) {
    return 0b01111111;
  } else if (value == 9) {
    return 0b01101111;
  } else if (value == 10) {
    return 0b01110111;  // A
  } else if (value == 11) {
    return 0b01111100;  // B
  } else if (value == 12) {
    return 0b00111001;  // C
  } else if (value == 13) {
    return 0b01011110;  // D
  } else if (value == 14) {
    return 0b01111001;  // E
  } else if (value == 15) {
    return 0b01110001;  // F
  }

  else {
    return 0b00000000;  // Return 0 for invalid digit
  }
}
