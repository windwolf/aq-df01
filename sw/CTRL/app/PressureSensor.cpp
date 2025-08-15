#include "stm32g4xx_hal.h"
#include "constants.h"
#include "PressureSensor.hpp"

#include "logger.hpp"
LOGGER("PressureSensor")

extern ADC_HandleTypeDef hadc1;

PressureSensor::PressureSensor() {
}

PressureSensor::~PressureSensor() {
}

void PressureSensor::start() {
  HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED);
  auto rst = HAL_ADC_Start_DMA(&hadc1, static_cast<uint32_t*>(static_cast<void*>(&this->_dataBuf)), 1);
  if (rst != HAL_OK) {
    LOG_E("Failed to start ADC DMA");
    return;
  }
  calibrate();
}

Result PressureSensor::calibrate() {
  // Thread::sleep(100);
  // uint32_t sum = 0;
  // for (uint32_t i = 0; i < PRESS_ADC_CALIBRATE_SAMPLING_COUNT; i++) {
  //   sum += this->_dataBuf;
  //   Thread::sleep((2));
  // }
  // sum /= PRESS_ADC_CALIBRATE_SAMPLING_COUNT;
  // this->_zeroOffset = static_cast<uint16_t>(sum);

  this->_zeroOffset = PRESS_ZERO_CURR_MA * R_PRESS_OHM * 4095 / 3.3f / 1000;  // Convert zero current to raw value
  return Result::kOk;
}

/**
 * @brief 
 * 
 * @return  raw value of pressure sensor.
 *          The value is the difference between the current value and the zero offset.
 */
uint16_t PressureSensor::getPressureRaw() const {
  int32_t rawValue = this->_dataBuf - this->_zeroOffset;
  if (rawValue < 0) {
    return 0;
  }
  return rawValue;
}

uint16_t PressureSensor::getPressure() const {
  // Convert raw value to kg
  uint32_t rawValue = this->getPressureRaw();
  return ConvertRawValueToKg(rawValue);
}
