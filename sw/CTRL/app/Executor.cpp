#include "Executor.hpp"
#include "shared/shared.hpp"
#include "constants.h"

#include "logger.hpp"

LOGGER("Executor")

Executor::~Executor() {
}

Result Executor::startPress(uint8_t speedLevel, uint16_t pressure) {
  if (kExecutorStateError == _status) {
    LOG_E("Skip start. Executor is in Error 0xFF");
    return Result::kGeneralError;  // Cannot start if in error state
  }

  if (kExecutorStateReady != _status) {
    LOG_E_INTERVAL(50, "Skip start. Executor is in %s 0x%02X", ExecutorStatusToString(_status), _status);
    return Result::kBusy;  // Cannot start if not ready
  }

  _commandTargetPressure = pressure;
  _commandSpeedLevel     = speedLevel;  // Store speed level

  _pendingCommand = kCommandStart;  // Set status to running

  return Result::kOk;  // Successfully set command
}

Result Executor::stopPress() {
  if (kExecutorStateError == _status) {
    LOG_E("Skip stop. Executor is in Error 0xFF");
    return Result::kGeneralError;  // Cannot start if in error state
  }

  if (kExecutorStateReturning == _status) {
    LOG_E_INTERVAL(50, "Skip stop. Executor is in %s 0x%02X", ExecutorStatusToString(_status), _status);
    return Result::kBusy;  // Cannot stopPress if returning to origin
  }
  _pendingCommand = kCommandStop;  // Set status to holding

  return Result::kOk;  // Successfully set command
}

Result Executor::releasePress() {
  if (kExecutorStateError == _status) {
    LOG_E("Skip release. Executor is in Error 0xFF");
    return Result::kGeneralError;  // Cannot start if in error state
  }

  if (kExecutorStateReady != _status) {
    LOG_E_INTERVAL(50, "Skip release. Executor is in %s 0x%02X", ExecutorStatusToString(_status), _status);
    return Result::kBusy;  // Cannot start if not ready
  }
  _pendingCommand = kCommandRelease;  // Set status to holding
  return Result::kOk;                 // Successfully set command
}

Result Executor::clearAlarm() {
  if (kExecutorStateError != _status) {
    LOG_E_INTERVAL(50, "Skip clear alarm. Executor is not in error");
    return Result::kGeneralError;  // Cannot clear alarm if not in error state
  }

  _pendingCommand = kCommandClearAlarm;
  return Result::kOk;  // Successfully set command
}

void Executor::run() {
  int16_t controlValueInt16 = 0;

  while (true) {
    _currentPressure = _pressureSensor.getPressure();

    // status transition
    do {
      if (_servoDriver.isAlarm()) {
        LOG_E("Servo driver Alarm.");
        _status = kExecutorStateError;  // Set status to error
        break;
      }

      switch (_status) {
        case kExecutorStateReady:
          switch (_pendingCommand) {
            case kCommandStart:
              _servoDriver.enable(true);
              _targetPressure = _commandTargetPressure;      // Set target pressure
              _speedLevel     = _commandSpeedLevel;          // Set speed level
              _status         = kExecutorStateRunningPress;  // Switch to pressing state
              _pendingCommand = kCommandNone;
              _pid.config.Kp  = (_speedLevel == 0) ? PID_KP_SLOW : PID_KP_FAST;    // Set Kp based on speed level
              _pid.config.Ki  = (_speedLevel == 0) ? PID_KI_SLOW : PID_KI_FAST;    // Set Ki based on speed level
              _pid.config.Kd  = (_speedLevel == 0) ? PID_KD_SLOW : PID_KD_FAST;    // Set Kd based on speed level
              _pid.config.tau = (_speedLevel == 0) ? PID_TAU_SLOW : PID_TAU_FAST;  // Set tau based on speed level
              _pid.config.outputLimitEnable     = true;                            // Enable output limit
              _pid.config.integratorLimitEnable = true;                            // Enable integrator limit
              _pid.config.outputLimitMax        = (_speedLevel == 0) ? SLOW_MODE_MAX_FREQ : FAST_MODE_MAX_FREQ;
              _pid.config.outputLimitMin        = -_pid.config.outputLimitMax;
              _pid.config.integratorLimitMax =
                (_speedLevel == 0) ? PID_INTEGRATOR_LIMIT_MAX_SLOW : PID_INTEGRATOR_LIMIT_MAX_FAST;
              _pid.config.integratorLimitMin =
                (_speedLevel == 0) ? PID_INTEGRATOR_LIMIT_MIN_SLOW : PID_INTEGRATOR_LIMIT_MIN_FAST;

              _pid.reset();  // Reset PID controller
              LOG_I("State: Ready -> Running");
              break;
            case kCommandStop:
              _pendingCommand = kCommandNone;
              _pid.reset();
              break;
            case kCommandRelease:
              _servoDriver.enable(true);
              _status         = kExecutorStateRunningRelease;  // Switch to releasing state
              _pendingCommand = kCommandNone;
              LOG_I("State: Ready -> Releaseing");
              break;
          }
          break;
        case kExecutorStateRunningFree:
        case kExecutorStateRunningPress:
        case kExecutorStateRunningHold:
          switch (_pendingCommand) {
            case kCommandStop:
              _servoDriver.enable(false);
              _status         = kExecutorStateReady;  // Switch to ready state
              _pendingCommand = kCommandNone;
              _pid.reset();
              LOG_I("State: Running -> Ready");
              break;
            case kCommandStart:
              _pendingCommand = kCommandNone;
              break;
            case kCommandRelease:
              _pendingCommand = kCommandNone;
              break;
          }
          if (_status != kExecutorStateReady) {
            int16_t pressureDiff = _currentPressure - (int32_t)_targetPressure;
            if (abs(pressureDiff) < PRESS_HOLD_THRESHOLD_KG) {
              if (_status != kExecutorStateRunningHold) {
                LOG_I("State: Running -> Holding");
              }
              _status = kExecutorStateRunningHold;  // Switch to holding state if pressure exceeds target
            } else {
              if (_currentPressure < FREE_RUNING_THRESHOLD_KG) {
                if (_status != kExecutorStateRunningFree) {
                  LOG_I("State: Running -> Free Running");
                }
                _status = kExecutorStateRunningFree;  // Switch to free running state if target
              } else {
                if (_status != kExecutorStateRunningPress) {
                  LOG_I("State: Holding -> Pressing");
                }
                _status = kExecutorStateRunningPress;  // Switch to pressing state if pressure is below target
              }
            }
          }

          break;
        case kExecutorStateRunningRelease:
          switch (_pendingCommand) {
            case kCommandStop:
              _servoDriver.enable(false);
              _status         = kExecutorStateReady;  // Switch to ready state
              _pendingCommand = kCommandNone;
              _pid.reset();
              LOG_I("State: Releasing -> Ready");
              break;
            case kCommandRelease:
              _pendingCommand = kCommandNone;
              break;
            case kCommandStart:
              _pendingCommand = kCommandNone;
              break;
          }
          break;
        case kExecutorStateError:
          _servoDriver.enable((false));
          if (_pendingCommand == kCommandClearAlarm) {
            _servoDriver.clearAlarm();       // Clear alert status
            _pendingCommand = kCommandNone;  // Reset pending command
            LOG_I("State: Error -> Ready");
          }
          if (!_servoDriver.isAlarm()) {
            _status = kExecutorStateReady;  // Switch to ready state
            LOG_I("State: Error -> Ready");
          }
          break;
        default:
          break;
      }
    } while (0);

    // status action
    switch (_status) {
      case kExecutorStateReady:
        _servoDriver.setSpeed(0);
        break;
      case kExecutorStateRunningFree: {
        controlValueInt16 = (_speedLevel == 0) ? SLOW_MODE_MAX_FREQ : FAST_MODE_MAX_FREQ;
        _servoDriver.setSpeed(controlValueInt16);  // Set speed to slow mode
      }

      break;
      case kExecutorStateRunningPress: {
        float controlValue = _pid.update(_targetPressure, _currentPressure);
        controlValueInt16  = static_cast<int16_t>(controlValue);
        _servoDriver.setSpeed(controlValueInt16);

        // LOG_I_INTERVAL(250, "RunningPress: Pressue: %d, Target: %d, Speed Level: %s, Control Value: %d",
        //                _currentPressure, _targetPressure, SpeedLevelToString(_speedLevel), controlValueInt16);
      }

      break;
      case kExecutorStateRunningHold: {
        _pid.update(_targetPressure, _currentPressure);
        _servoDriver.setSpeed(0);
        // LOG_I_INTERVAL(250, "RunningHold: Pressue: %d, Target: %d, Speed Level: %s, Control Value: 0", _currentPressure,
        //                _targetPressure, SpeedLevelToString(_speedLevel));
      }

      break;
      case kExecutorStateRunningRelease:
        _servoDriver.setSpeed(-FAST_MODE_MAX_FREQ);
        break;
      case kExecutorStateError:
        _servoDriver.setSpeed(0);
      default:
        break;
    }
    LOG_I_INTERVAL(250, "%s: Pressue: %d, Target: %d, Speed Level: %s, Control Value: %d",
                   ExecutorStatusToString(_status), _currentPressure, _targetPressure, SpeedLevelToString(_speedLevel),
                   controlValueInt16);
    Thread::sleep(2);  // Sleep to avoid busy waiting
  }
}
