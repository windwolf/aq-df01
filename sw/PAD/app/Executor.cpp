#include "Executor.hpp"
#include "shared/shared.hpp"
#include "constants.h"

#include "logger.hpp"

LOGGER("Executor")

Executor::~Executor() {
}

void Executor::run() {
  while (true) {
    updateState();

    doKeyAction();

    Thread::sleep(5);
  }
}

void Executor::doKeyAction() {
  updateKeyEvents();
  switch (_state.currentMode) {
    case AppMode::kIdle:
      if (_stopEvent == KeyEvent::kClick) {
        _commandTx.sendCommandStop();
      } else if (_releaseEvent == KeyEvent::kClick) {
        _commandTx.sendCommandRelease();
      } else if (_startEvent == KeyEvent::kClick) {
        _commandTx.sendCommandStart(_state.targetPressure, _state.targetSpeedLevel);
      } else if (_selEvent == KeyEvent::kClick) {
        _state.currentMode       = AppMode::kSetting;
        _state.settingPressure   = _state.targetPressure;
        _state.settingSpeedLevel = _state.targetSpeedLevel;
        _state.settingGrid       = 0;  // Reset setting grid
      }
      break;
    case AppMode::kSetting:
      if (_stopEvent == KeyEvent::kClick) {
        _commandTx.sendCommandStop();
      } else if (_selEvent == KeyEvent::kClick) {
        _state.targetPressure   = _state.settingPressure;
        _state.targetSpeedLevel = _state.settingSpeedLevel;
        _state.currentMode      = AppMode::kIdle;  // Exit setting mode
      } else if (_escEvent == KeyEvent::kClick) {
        _state.settingGrid       = 0;  // Reset setting grid
        _state.settingPressure   = 0;
        _state.settingSpeedLevel = 0;
        _state.currentMode       = AppMode::kIdle;  // Exit setting mode
      } else if (_leftEvent == KeyEvent::kClick) {
        _state.settingGrid = (_state.settingGrid + 1) % 5;  // Cycle through grids
      } else if (_rightEvent == KeyEvent::kClick) {
        _state.settingGrid = (_state.settingGrid + 4) % 5;  // Cycle through grids
      } else if (_incEvent == KeyEvent::kClick) {
        if (_state.settingGrid == 0) {
          _state.settingSpeedLevel = (_state.settingSpeedLevel + 1) % 2;  // Toggle speed level
        } else if (_state.settingGrid == 1) {
          _state.settingPressure += 1000;  // Increment pressure
          if (_state.settingPressure > PRESS_MAX_SCALE_KG) {
            _state.settingPressure = PRESS_MAX_SCALE_KG;  // Cap at max scale
          }
        } else if (_state.settingGrid == 2) {
          _state.settingPressure += 100;  // Increment speed level
          if (_state.settingPressure > PRESS_MAX_SCALE_KG) {
            _state.settingPressure = PRESS_MAX_SCALE_KG;  // Cap at max scale
          }
        } else if (_state.settingGrid == 3) {
          _state.settingPressure += 10;  // Increment pressure
          if (_state.settingPressure > PRESS_MAX_SCALE_KG) {
            _state.settingPressure = PRESS_MAX_SCALE_KG;  // Cap at max scale
          }
        } else if (_state.settingGrid == 4) {
          _state.settingPressure += 1;  // Increment pressure
          if (_state.settingPressure > PRESS_MAX_SCALE_KG) {
            _state.settingPressure = PRESS_MAX_SCALE_KG;  // Cap at max scale
          }
        }
      } else if (_decEvent == KeyEvent::kClick) {
        if (_state.settingGrid == 0) {
          _state.settingSpeedLevel = (_state.settingSpeedLevel + 1) % 2;  // Toggle speed level
        } else if (_state.settingGrid == 1) {
          _state.settingPressure -= 1000;  // Increment pressure
          if (_state.settingPressure < 0) {
            _state.settingPressure = 0;  // Cap at min scale
          }
        } else if (_state.settingGrid == 2) {
          _state.settingPressure -= 100;  // Increment speed level
          if (_state.settingPressure < 0) {
            _state.settingPressure = 0;  // Cap at min scale
          }
        } else if (_state.settingGrid == 3) {
          _state.settingPressure -= 10;  // Increment pressure
          if (_state.settingPressure < 0) {
            _state.settingPressure = 0;  // Cap at min scale
          }
        } else if (_state.settingGrid == 4) {
          _state.settingPressure -= 1;  // Increment pressure
          if (_state.settingPressure < 0) {
            _state.settingPressure = 0;  // Cap at min scale
          }
        }
      }
      break;
    case AppMode::kRunning:
      if (_stopEvent == KeyEvent::kClick) {
        _commandTx.sendCommandStop();
      } else if (_selEvent == KeyEvent::kClick) {
        if (_state.currentDisplayMode == AppDisplayMode::kCurrent) {
          _state.currentDisplayMode = AppDisplayMode::kTarget;
        } else {
          _state.currentDisplayMode = AppDisplayMode::kCurrent;
        }
      }
      break;
    case AppMode::kReleasing:
      if (_stopEvent == KeyEvent::kClick) {
        _commandTx.sendCommandStop();
      } else if (_selEvent == KeyEvent::kClick) {
        if (_state.currentDisplayMode == AppDisplayMode::kCurrent) {
          _state.currentDisplayMode = AppDisplayMode::kTarget;
        } else {
          _state.currentDisplayMode = AppDisplayMode::kCurrent;
        }
      }
      break;
    case AppMode::kError:
      if (_stopEvent == KeyEvent::kClick) {
        _commandTx.sendCommandClearAlarm();
      }
      break;
    default:
      break;
  }
}

void Executor::updateKeyEvents() {
  _selBtn.update();
  _escBtn.update();
  _startBtn.update();
  _stopBtn.update();
  _releaseBtn.update();
  _incBtn.update();
  _decBtn.update();
  _leftBtn.update();
  _rightBtn.update();

  _selEvent     = _selBtn.getEvent();
  _escEvent     = _escBtn.getEvent();
  _startEvent   = _startBtn.getEvent();
  _stopEvent    = _stopBtn.getEvent();
  _releaseEvent = _releaseBtn.getEvent();
  _incEvent     = _incBtn.getEvent();
  _decEvent     = _decBtn.getEvent();
  _leftEvent    = _leftBtn.getEvent();
  _rightEvent   = _rightBtn.getEvent();

  if (_selEvent == KeyEvent::kClick) {
    LOG_I("SEL button clicked");
  }
  if (_escEvent == KeyEvent::kClick) {
    LOG_I("ESC button clicked");
  }
  if (_startEvent == KeyEvent::kClick) {
    LOG_I("START button clicked");
  }
  if (_stopEvent == KeyEvent::kClick) {
    LOG_I("STOP button clicked");
  }
  if (_releaseEvent == KeyEvent::kClick) {
    LOG_I("RELEASE button clicked");
  }
  if (_incEvent == KeyEvent::kClick) {
    LOG_I("INC button clicked");
  }
  if (_decEvent == KeyEvent::kClick) {
    LOG_I("DEC button clicked");
  }
  if (_leftEvent == KeyEvent::kClick) {
    LOG_I("LEFT button clicked");
  }
  if (_rightEvent == KeyEvent::kClick) {
    LOG_I("RIGHT button clicked");
  }
}

void Executor::updateState() {
  _state.deviceStatus = _stateRx.getReportedState();

  switch (_state.deviceStatus.status) {
    case kExecutorStateReady:
      if (_state.currentMode != AppMode::kIdle && _state.currentMode != AppMode::kSetting) {
        _state.currentMode = AppMode::kIdle;
        LOG_I("State changed to Idle");
      }
      break;
    case kExecutorStateRunning:
    case kExecutorStateRunningFree:
    case kExecutorStateRunningPress:
    case kExecutorStateRunningHold:
      _state.currentMode = AppMode::kRunning;
      if (_state.deviceStatus.status == kExecutorStateRunningPress) {
        LOG_I("State changed to Running: Pressing");
      } else if (_state.deviceStatus.status == kExecutorStateRunningHold) {
        LOG_I("State changed to Running: Holding");
      } else if (_state.deviceStatus.status == kExecutorStateRunningFree) {
        LOG_I("State changed to Running: Free");
      }
      break;
    case kExecutorStateRunningRelease:
      _state.currentMode = AppMode::kReleasing;
      LOG_I("State changed to Releasing");
      /* code */
      break;
    case kExecutorStateError:
      _state.currentMode = AppMode::kError;
      LOG_I("State changed to Error");
      /* code */
      break;

    default:
      break;
  }
}

void Executor::cmdStart() {
}
