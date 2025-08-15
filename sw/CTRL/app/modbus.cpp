#include "modbus.hpp"
#include <string.h>

using namespace wibot;

ModBus::ModBus(Uart& uart) : _uart(uart) {
    // 初始化缓冲区
    memset(_txBuf, 0, sizeof(_txBuf));
    memset(_rxBuf, 0, sizeof(_rxBuf));
}

ModBus::~ModBus() {
}

Result ModBus::readHoldingRegisters(uint8_t slaveAddr, uint16_t startAddr, uint16_t quantity, uint16_t* data) {
    if (quantity == 0 || quantity > 125 || data == nullptr) {
        return Result::kInvalidParameter;
    }

    // 构建请求数据
    uint8_t requestData[4];
    requestData[0] = (startAddr >> 8) & 0xFF;  // 起始地址高字节
    requestData[1] = startAddr & 0xFF;         // 起始地址低字节
    requestData[2] = (quantity >> 8) & 0xFF;   // 寄存器数量高字节
    requestData[3] = quantity & 0xFF;          // 寄存器数量低字节

    // 使用_buildRequest组装完整的发送帧
    uint16_t frameLength =
        _buildRequest(slaveAddr, (uint8_t)ModBusFunctionCode::READ_HOLDING_REGISTERS, requestData, 4);

    // 发送请求并接收响应
    uint16_t rxLength = 0;
    Result   result   = _sendAndReceive(frameLength, &rxLength);
    if (result != Result::kOk) {
        return result;
    }

    // 检查最小响应长度（功能码 + 字节数 + 至少0字节数据）
    if (rxLength < 5) {  // 地址(1) + 功能码(1) + 字节数(1) + CRC(2) = 最小5字节
        return Result::kGeneralError;
    }

    // 检查字节数是否与请求的寄存器数量匹配
    uint8_t expectedByteCount = quantity * 2;
    if (_rxBuf[2] != expectedByteCount) {
        return Result::kGeneralError;
    }

    // 检查实际响应长度是否与声明的字节数匹配
    uint16_t expectedResponseLength = 3 + expectedByteCount + 2;  // 地址(1) + 功能码(1) + 字节数(1) + 数据 + CRC(2)
    if (rxLength != expectedResponseLength) {
        return Result::kGeneralError;
    }

    // 提取数据（大端序转换）
    for (uint16_t i = 0; i < quantity; i++) {
        data[i] = ((uint16_t)_rxBuf[3 + i * 2] << 8) | _rxBuf[4 + i * 2];
    }

    return Result::kOk;
}

Result ModBus::writeSingleRegister(uint8_t slaveAddr, uint16_t regAddr, uint16_t value) {
    // 构建请求数据
    uint8_t requestData[4];
    requestData[0] = (regAddr >> 8) & 0xFF;  // 寄存器地址高字节
    requestData[1] = regAddr & 0xFF;         // 寄存器地址低字节
    requestData[2] = (value >> 8) & 0xFF;    // 值高字节
    requestData[3] = value & 0xFF;           // 值低字节

    // 使用_buildRequest组装完整的发送帧
    uint16_t frameLength = _buildRequest(slaveAddr, (uint8_t)ModBusFunctionCode::WRITE_SINGLE_REGISTER, requestData, 4);

    // 发送请求并接收响应
    uint16_t rxLength = 0;
    Result   result   = _sendAndReceive(frameLength, &rxLength);
    if (result != Result::kOk) {
        return result;
    }

    // 检查响应长度（应该是8字节：地址+功能码+4字节数据+CRC）
    if (rxLength != 8) {
        return Result::kGeneralError;
    }

    // 验证响应数据（应该与请求数据相同）
    if (_rxBuf[2] != requestData[0] ||  // 寄存器地址高字节
        _rxBuf[3] != requestData[1] ||  // 寄存器地址低字节
        _rxBuf[4] != requestData[2] ||  // 寄存器值高字节
        _rxBuf[5] != requestData[3]) {  // 寄存器值低字节
        return Result::kGeneralError;
    }

    return Result::kOk;
}

Result ModBus::writeMultipleRegisters(uint8_t slaveAddr, uint16_t startAddr, uint16_t quantity, const uint16_t* data) {
    if (quantity == 0 || quantity > 123 || data == nullptr) {
        return Result::kInvalidParameter;
    }

    // 构建请求数据
    uint8_t  requestData[5 + quantity * 2];
    uint16_t dataIndex = 0;

    requestData[dataIndex++] = (startAddr >> 8) & 0xFF;  // 起始地址高字节
    requestData[dataIndex++] = startAddr & 0xFF;         // 起始地址低字节
    requestData[dataIndex++] = (quantity >> 8) & 0xFF;   // 寄存器数量高字节
    requestData[dataIndex++] = quantity & 0xFF;          // 寄存器数量低字节
    requestData[dataIndex++] = quantity * 2;             // 字节数

    // 填充数据（大端序）
    for (uint16_t i = 0; i < quantity; i++) {
        requestData[dataIndex++] = (data[i] >> 8) & 0xFF;  // 高字节
        requestData[dataIndex++] = data[i] & 0xFF;         // 低字节
    }

    // 使用_buildRequest组装完整的发送帧
    uint16_t frameLength =
        _buildRequest(slaveAddr, (uint8_t)ModBusFunctionCode::WRITE_MULTIPLE_REGISTERS, requestData, dataIndex);

    // 发送请求并接收响应
    uint16_t rxLength = 0;
    Result   result   = _sendAndReceive(frameLength, &rxLength);
    if (result != Result::kOk) {
        return result;
    }

    // 检查响应长度（应该是8字节：地址+功能码+4字节数据+CRC）
    if (rxLength != 8) {
        return Result::kGeneralError;
    }

    // 验证响应数据（应该与请求中的前4字节相同）
    if (_rxBuf[2] != ((startAddr >> 8) & 0xFF) ||  // 起始地址高字节
        _rxBuf[3] != (startAddr & 0xFF) ||         // 起始地址低字节
        _rxBuf[4] != ((quantity >> 8) & 0xFF) ||   // 寄存器数量高字节
        _rxBuf[5] != (quantity & 0xFF)) {          // 寄存器数量低字节
        return Result::kGeneralError;
    }

    return Result::kOk;
}

uint16_t ModBus::_buildRequest(uint8_t slaveAddr, uint8_t funcCode, const uint8_t* data, uint16_t dataLength) {
    uint16_t frameLength = 0;

    // 从机地址
    _txBuf[frameLength++] = slaveAddr;

    // 功能码
    _txBuf[frameLength++] = funcCode;

    // 复制数据
    if (data != nullptr && dataLength > 0) {
        memcpy(&_txBuf[frameLength], data, dataLength);
        frameLength += dataLength;
    }

    // 计算并添加CRC
    uint16_t crc          = _calculateCRC(_txBuf, frameLength);
    _txBuf[frameLength++] = crc & 0xFF;         // CRC低字节
    _txBuf[frameLength++] = (crc >> 8) & 0xFF;  // CRC高字节

    return frameLength;
}

Result ModBus::_validateResponse(uint8_t expectedSlaveAddr, uint8_t expectedFuncCode, uint16_t rxLength,
                                 uint16_t expectedLength) {
    // 1. 检查最小长度（至少要有地址、功能码、CRC）
    if (rxLength < 4) {
        return Result::kGeneralError;
    }

    // 2. 验证CRC
    if (!_verifyCRC(_rxBuf, rxLength)) {
        return Result::kGeneralError;
    }

    // 3. 检查从机地址
    if (_rxBuf[0] != expectedSlaveAddr) {
        return Result::kGeneralError;
    }

    // 4. 检查功能码是否正确
    if (_rxBuf[1] != expectedFuncCode) {
        return Result::kGeneralError;
    }

    // 5. 检查响应长度（如果指定了期望长度）
    if (expectedLength > 0 && rxLength != expectedLength) {
        return Result::kGeneralError;
    }

    return Result::kOk;
}

Result ModBus::_sendAndReceive(uint16_t txLength, uint16_t* rxLength) {
    WaitHandler wh     = WaitHandler();
    // 发送数据
    Result      result = _uart.write(_txBuf, txLength, wh);
    if (result != Result::kOk) {
        return result;
    }

    // 等待接收完成
    result = wh.wait(300);
    if (result != Result::kOk) {
        return result;
    }

    wh.reset();

    // === 接收响应 ===
    // 使用readToIdle一次性接收完整响应帧
    result = _uart.readToIdle(_rxBuf, sizeof(_rxBuf), wh);
    if (result != Result::kOk) {
        return result;
    }

    uint8_t expectedSlaveAddr = _txBuf[0];  // 从发送帧中获取预期的从机地址
    uint8_t expectedFuncCode  = _txBuf[1];

    // 等待接收完成
    result = wh.wait(300);
    if (result != Result::kOk) {
        return result;
    }

    uint16_t actualRxLength = _uart.getReadLength();

    // 进行基本响应验证（地址、CRC、最小长度，但不验证功能码）
    // 1. 检查最小长度（至少要有地址、功能码、CRC）
    if (actualRxLength < 4) {
        return Result::kGeneralError;
    }

    // 3. 检查从机地址
    if (_rxBuf[0] != expectedSlaveAddr) {
        return Result::kGeneralError;
    }

    // 4. 检查功能码是否正确
    if (_rxBuf[1] != expectedFuncCode) {
        return Result::kGeneralError;
    }

    // 检查是否为异常响应
    if (_rxBuf[1] & 0x80) {
        // 异常响应，帧长度固定为5字节：地址(1) + 功能码(1) + 异常码(1) + CRC(2)
        actualRxLength = 5;
    }

    // 2. 验证CRC
    if (!_verifyCRC(_rxBuf, actualRxLength)) {
        return Result::kGeneralError;
    }

    // 返回接收长度
    if (rxLength != nullptr) {
        *rxLength = actualRxLength;
    }
    return Result::kOk;
}

uint16_t ModBus::_calculateCRC(const uint8_t* data, uint16_t length) {
    uint16_t crc = 0xFFFF;

    for (uint16_t i = 0; i < length; i++) {
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 0x0001) {
                crc = (crc >> 1) ^ 0xA001;  // ModBus多项式
            } else {
                crc >>= 1;
            }
        }
    }

    return crc;
}

bool ModBus::_verifyCRC(const uint8_t* data, uint16_t length) {
    if (length < 3) {
        return false;
    }

    // 计算除CRC外的数据的CRC
    uint16_t calculatedCRC = _calculateCRC(data, length - 2);

    // 提取接收到的CRC（小端序）
    uint16_t receivedCRC = data[length - 2] | (data[length - 1] << 8);

    return calculatedCRC == receivedCRC;
}
