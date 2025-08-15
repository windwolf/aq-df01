#ifndef EXECUTOR_HPP
#define EXECUTOR_HPP

#pragma once

#include "base.hpp"
#include "pin.hpp"
#include "pid/pid.hpp"
#include "PressureSensor.hpp"
#include "ServoDriver.hpp"
#include "constants.h"
#include "shared/shared.hpp"

using namespace wibot;
class Executor : public Thread {
 public:
  Executor(PressureSensor& pressureSensor, ServoDriver& servoDriver)
    : Thread("Executor", Buffer(_stackBuf, sizeof(_stackBuf)), 3, false),
      _pressureSensor(pressureSensor),
      _servoDriver(servoDriver),
      _pid() {
    _pid.config.mode                  = PidControllerMode::kSerial;
    _pid.config.outputLimitEnable     = true;             // outputLimitEnable
    _pid.config.integratorLimitEnable = true;             // integratorLimitEnable
    _pid.config.sampleTime            = PID_SAMPLE_TIME;  // sampleTime
  }
  ~Executor();

  /**
     * @brief 
     * 
     * @param speedLevel. 0: 30mm/min, 1: 100mm/min 
     * @param pressure Target pressure in KG.
     */
  Result startPress(uint8_t speedLevel, uint16_t pressure);
  Result stopPress();
  Result releasePress();
  Result clearAlarm();

  void run() override;

  uint8_t getStatus() const {
    return _status;
  }

  /**
     * @brief Get the Target Pressure object
     * 
     * @return uint16_t Unit: KG
     */
  uint16_t getTargetPressure() const {
    return _targetPressure;
  }

  /**
     * @brief Get the Pressure object
     * 
     * @return uint16_t Unit: KG
     */
  uint16_t getPressure() const {
    return _currentPressure;  // Convert raw value to kg
  }

  uint8_t getSpeedLevel() const {
    return _speedLevel;
  }

  uint16_t getErrorCode() const {
    return _servoDriver.gethAlertStatus();
  }

 private:
  void _startup();

 private:
  uint8_t         _stackBuf[2048] = {0};  // Stack buffer for the threads
  PressureSensor& _pressureSensor;
  ServoDriver&    _servoDriver;

  PidController _pid;

 private:
  uint16_t _targetPressure        = 0;  // Target pressure in KG;
  uint8_t  _speedLevel            = 0;
  uint16_t _currentPressure       = 0;  // Current pressure in KG;
  uint8_t  _pendingCommand        = 0;  // Command byte for the executor
  uint16_t _commandTargetPressure = 0;  // Target pressure in KG;
  uint8_t  _commandSpeedLevel     = 0;
  uint8_t  _status                = kExecutorStateReady;  // kState

  bool _isTestMode = false;  // 是否为测试模式
};

#endif  //EXECUTOR_HPP