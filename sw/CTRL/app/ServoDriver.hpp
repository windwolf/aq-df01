#ifndef SERVE_H
#define SERVE_H

#pragma once
#include "hal-uart.hpp"
#include "pin.hpp"
#include "modbus.hpp"
#include "main.h"
#include <tim.h>
#include <usart.h>

using namespace wibot;

//
class ServoDriver {
 public:
  ServoDriver()
    : _posTimer(&htim1),
      _dirPin(GPO_MT_DIR_GPIO_Port, GPO_MT_DIR_Pin),
      _COINPin(GPI_MT_COIN_GPIO_Port, GPI_MT_COIN_Pin),
      _alarmPin(GPI_MT_ALM_GPIO_Port, GPI_MT_ALM_Pin),
      _uart(&huart1, "modbus", false),
      _modBus(_uart) {
    _COINPin.config.inverse       = true;
    _COINPin.config.debounceTime  = 50;  // 50ms debounce time
    _alarmPin.config.inverse      = true;
    _alarmPin.config.debounceTime = 50;  // 50ms debounce time
  };
  ~ServoDriver();

 public:
  void returnToOrigin();

  void startup();

  void     clearAlarm();
  uint64_t getAbsolutePosition() const {
    return _position;
  }

  /**
     * @brief Set the Speed object
     * 
     * @param speed in Hz. -25000 ~ 25000
     */
  void setSpeed(int16_t speed);

  void enable(bool enable);

  uint16_t gethAlertStatus();

  bool isAlarm();

 private:
  void _refleshAbsolutePosition();
  void _waitForCoin();

  void _setTimerParameters(int16_t freq);

 private:
  TIM_HandleTypeDef* _posTimer;
  Pin                _dirPin;
  Pin                _COINPin;   // Coin pin
  Pin                _alarmPin;  // Alert pin
  Uart               _uart;
  ModBus             _modBus;

  uint32_t _position;

  bool _hasPeddingCommand = false;
};

#endif