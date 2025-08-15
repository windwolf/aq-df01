#ifndef PRESSURESENSOR_H
#define PRESSURESENSOR_H

#include "base.hpp"

#pragma once

using namespace wibot;

class PressureSensor {
 public:
  PressureSensor();
  ~PressureSensor();

  void start();

  Result calibrate();

  /**
     * @brief Get the Pressure ADC RAW object
     * 
     * @return uint16_t 
     */
  uint16_t getPressureRaw() const;

  uint16_t getPressure() const;

 private:
  uint16_t _dataBuf;
  uint16_t _zeroOffset = 0;  // Zero offset for pressure sensor
};

#endif  //PRESSURESENSOR_H