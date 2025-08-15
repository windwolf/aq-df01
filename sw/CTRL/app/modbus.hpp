#ifndef MODBUS_HPP
#define MODBUS_HPP

#pragma once

#include "base.hpp"
#include "hal-uart.hpp"
#include "wait-handler.hpp"

using namespace wibot;

// ModBus 功能码定义
enum class ModBusFunctionCode : uint8_t {
    READ_COILS               = 0x01,  // not implemented
    READ_DISCRETE_INPUTS     = 0x02,  // not implemented
    READ_HOLDING_REGISTERS   = 0x03,
    READ_INPUT_REGISTERS     = 0x04,  // not implemented
    WRITE_SINGLE_COIL        = 0x05,  // not implemented
    WRITE_SINGLE_REGISTER    = 0x06,
    WRITE_MULTIPLE_COILS     = 0x0F,  // not implemented
    WRITE_MULTIPLE_REGISTERS = 0x10
};

class ModBus {
   public:
    ModBus(Uart& uart);
    ~ModBus();

    // 读保持寄存器
    Result readHoldingRegisters(uint8_t slaveAddr, uint16_t startAddr, uint16_t quantity, uint16_t* data);

    // 写单个寄存器
    Result writeSingleRegister(uint8_t slaveAddr, uint16_t regAddr, uint16_t value);

    // 写多个寄存器
    Result writeMultipleRegisters(uint8_t slaveAddr, uint16_t startAddr, uint16_t quantity, const uint16_t* data);

   private:
    // 底层发送RTU请求并接收响应（使用内部缓冲区）
    Result   _sendAndReceive(uint16_t txLength, uint16_t* rxLength);
    // 组装请求帧到_txBuf（包含地址、功能码、数据、CRC）
    uint16_t _buildRequest(uint8_t slaveAddr, uint8_t funcCode, const uint8_t* data, uint16_t dataLength);
    // 检查响应的基本有效性（从机地址、功能码、长度）
    Result   _validateResponse(uint8_t expectedSlaveAddr, uint8_t expectedFuncCode, uint16_t rxLength, uint16_t expectedLength);
    uint16_t _calculateCRC(const uint8_t* data, uint16_t length);
    bool     _verifyCRC(const uint8_t* data, uint16_t length);

   private:
    uint8_t _txBuf[256];
    uint8_t _rxBuf[256];

    Uart&       _uart;
};

#endif  //MODBUS_HPP