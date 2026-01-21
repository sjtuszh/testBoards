// 485.hpp
// RS485通信类头文件
// 使用USART2 (PA2-TX, PA3-RX)进行通信，支持HEX数据收发

#pragma once

#include "main.h"
#include <cstdint>
#include <vector>

class RS485 {
public:
    // 构造函数
    RS485();
    
    // 析构函数
    ~RS485();
    
    // 初始化RS485通信
    bool init(uint32_t baudrate = 115200);
    
    // 发送HEX数据
    bool sendHex(const uint8_t* data, uint16_t length);
    
    // 发送HEX数据（使用vector）
    bool sendHex(const std::vector<uint8_t>& data);
    
    // 接收HEX数据（阻塞式）
    bool receiveHex(uint8_t* buffer, uint16_t bufferSize, uint16_t* receivedLength, uint32_t timeout = 100);
    
    // 接收HEX数据（阻塞式，使用vector）
    bool receiveHex(std::vector<uint8_t>& data, uint32_t timeout = 100);
    
    // 检查是否有数据可读
    bool available();
    
    // 清空接收缓冲区
    void flush();
    
    // 设置发送完成回调
    void setTxCompleteCallback(void (*callback)(void));
    
    // 设置接收完成回调
    void setRxCompleteCallback(void (*callback)(const uint8_t*, uint16_t));
    
    // 设置方向控制引脚（如果需要硬件控制收发方向）
    void setDirectionPin(GPIO_TypeDef* gpioPort, uint16_t gpioPin);
    
    // 设置为发送模式
    void setTransmitMode();
    
    // 设置为接收模式
    void setReceiveMode();
    
    // 获取错误状态
    uint32_t getErrorStatus() const { return errorStatus_; }
    
    // 清除错误状态
    void clearErrorStatus() { errorStatus_ = 0; }
    
    // 获取发送字节数统计
    uint32_t getTxBytesCount() const { return txBytesCount_; }
    
    // 获取接收字节数统计
    uint32_t getRxBytesCount() const { return rxBytesCount_; }
    
    // 重置统计计数器
    void resetCounters() { txBytesCount_ = 0; rxBytesCount_ = 0; }

private:
    // 发送完成回调函数
    void (*txCompleteCallback_)(void);
    
    // 接收完成回调函数
    void (*rxCompleteCallback_)(const uint8_t*, uint16_t);
    
    // 方向控制引脚
    GPIO_TypeDef* directionPort_;
    uint16_t directionPin_;
    
    // 错误状态
    uint32_t errorStatus_;
    
    // 统计计数器
    uint32_t txBytesCount_;
    uint32_t rxBytesCount_;
    
    // 私有方法
    bool waitForTransmitComplete(uint32_t timeout);
    
    // 静态中断处理函数
    static void uartTxCompleteCallback(UART_HandleTypeDef* huart);
    static void uartRxCompleteCallback(UART_HandleTypeDef* huart);
    
    // 静态实例指针（用于中断回调）
    static RS485* instance_;
};