

#include "ServoDriver.hpp"
#include "constants.h"

//信捷 DS5L2 伺服驱动器

ServoDriver::~ServoDriver() {
}
/**
 * @brief 设置伺服电机的速度
 * 
 * @param speed Hz. -25000 ~ 25000
 */
void ServoDriver::setSpeed(int16_t speed) {
  _setTimerParameters(speed);
  if (speed == 0) {
    LL_TIM_DisableAllOutputs(_posTimer->Instance);
    LL_TIM_DisableCounter(_posTimer->Instance);
    return;
  } else {
    LL_TIM_EnableAllOutputs(_posTimer->Instance);
    LL_TIM_EnableCounter(_posTimer->Instance);
  }
}

void ServoDriver::enable(bool enable) {
  if (enable) {
    _modBus.writeSingleRegister(0x01, 0x2105, 0x0001);
  } else {
    //_modBus.writeSingleRegister(0x01, 0x2105, 0x0000);
  }
}

uint16_t ServoDriver::gethAlertStatus() {
  // U1-00 : 0x1100
  uint16_t alertStatus = 0;
  _modBus.readHoldingRegisters(0x01, 0x1100, 1, (uint16_t*)&alertStatus);
  return alertStatus;
}

bool ServoDriver::isAlarm() {
  return (_alarmPin.read() == PinStatus::kSet);
}

void ServoDriver::_refleshAbsolutePosition() {
  uint64_t position = 0;
  // U0-94 ~ 97   : 0x105E - 0x1061
  // U0-14 ~ 15 :
  _modBus.readHoldingRegisters(0x01, 0x105E, 4, (uint16_t*)&position);
}

void ServoDriver::_waitForCoin() {
  // 等待 COIN 引脚变为高电平
  while (_COINPin.read() == PinStatus::kReset) {
    Thread::sleep(1);
  }
}
/**
 * @brief 设置定时器参数
 * 
 * @param speed 速度参数, 单位为脉冲频率. -25000 ~ 25000
 * 0: 停止
 * 1: 1Hz
 * ...
 * 25000: 25kHz
 */
void ServoDriver::_setTimerParameters(int16_t freq) {
  if ((freq < -FAST_MODE_MAX_FREQ) || (freq > FAST_MODE_MAX_FREQ)) {
    return;  // 超出范围
  }

  // 螺杆导程: 10mm/rev
  // 减速机比: 1:15
  // 要求: 快速模式: 100mm/min
  // 则, 电机转速 = 100mm/min / (10mm/rev * 1/15) = 150rpm
  // 电机每圈10000个脉冲, 150rpm = 150 * 10000 / 60 = 25000个脉冲/秒 = 25kHz
  // TIM 计数频率: 50kHz
  // Period+1, 脉冲频率
  // 2, 25kHz
  // 1000, 50Hz
  // 5000, 10Hz
  // 25000, 2Hz
  // 50000, 1Hz
  _dirPin.write(freq > 0 ? PinStatus::kSet : PinStatus::kReset);  // 设置方向引脚
  uint32_t arValue = TIM1_COUNTER_FREQ / abs(freq);
  uint32_t ar      = arValue - 1;  // 取绝对值
  if (ar < 0) {
    ar = 0;
  }
  LL_TIM_SetAutoReload(_posTimer->Instance, ar);  // 设置自动重载寄存器
  uint32_t cc = arValue / 2;                      // 设置比较寄存器
  if (cc < 1) {
    cc = 1;
  }
  LL_TIM_OC_SetCompareCH1(_posTimer->Instance, cc);
}

void ServoDriver::returnToOrigin() {
  // P0-01 0x0001: 0x0005 内部位置模式
  // P4-03 0x0403: 0x0131 不等待, 绝对定位, 根据F2-09的值来定
  // P4-04 0x0404: 1 有效段数1
  // P4-10 0x040A: 0x0000 绝对位置
  // P4-11 0x040B: 0x0000 绝对位置
  // P4-12 0x040C: 10000 转速 1000rpm
  // P4-13 0x040D: 500 梯形加速 500ms
  // P4-14 0x040E: 500 梯形减速 500ms
  // P4-16 0x0410: 0x0000 调整时间 0ms

  // F2-09 0x2209: 0
  // F2-09 0x2209: 1 启动第一段

  // P0-01 0x0001: 0x0006 // 外部脉冲模式

  _modBus.writeSingleRegister(0x01, 0x0001, 0x0005);  // 内部位置模式
  _modBus.writeSingleRegister(0x01, 0x0403, 0x0131);  // 不等待, 绝对定位, 根据F2-09
  _modBus.writeSingleRegister(0x01, 0x0404, 0x0001);  // 有效段数1
  _modBus.writeSingleRegister(0x01, 0x040A, 0x0000);  // 绝对位置
  _modBus.writeSingleRegister(0x01, 0x040B, 0x0000);  // 绝对位置
  _modBus.writeSingleRegister(0x01, 0x040C, 0x2710);  // 转速 10000rpm
  _modBus.writeSingleRegister(0x01, 0x040D, 0x01F4);  // 梯形加速 500ms
  _modBus.writeSingleRegister(0x01, 0x040E, 0x01F4);  // 梯形减速 500ms
  _modBus.writeSingleRegister(0x01, 0x0410, 0x0000);  // 调整时间 0ms

  _modBus.writeSingleRegister(0x01, 0x2209, 0x0000);  // F2-09: 0
  _modBus.writeSingleRegister(0x01, 0x2209, 0x0001);  // F2-09: 1 启动第一段

  _waitForCoin();

  _modBus.writeSingleRegister(0x01, 0x0001, 0x0006);  // 外部脉冲模式
}

void ServoDriver::startup() {
  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
  LL_TIM_EnableAllOutputs(_posTimer->Instance);
}

void ServoDriver::clearAlarm() {
  // F0-00:
  _modBus.writeSingleRegister(0x01, 0x2000, 0x0001);  // 内部位置模式
}
