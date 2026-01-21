// 485.cpp
// RS485通信类实现
// 使用USART2 (PA2-TX, PA3-RX)进行通信，支持HEX数据收发

#include "485.hpp"
#include "usart.h"
#include <cstring>

// 静态实例指针初始化
RS485* RS485::instance_ = nullptr;

// 构造函数
RS485::RS485() :
    txCompleteCallback_(nullptr),
    rxCompleteCallback_(nullptr),
    directionPort_(nullptr),
    directionPin_(0),
    errorStatus_(0),
    txBytesCount_(0),
    rxBytesCount_(0)
{
    instance_ = this;
}

// 析构函数
RS485::~RS485()
{
    if (instance_ == this) {
        instance_ = nullptr;
    }
}

// 初始化RS485通信
bool RS485::init(uint32_t baudrate)
{
    // USART2已经在usart.c中初始化，这里只需要设置波特率
    huart2.Init.BaudRate = baudrate;
    
    // 重新初始化UART
    if (HAL_UART_Init(&huart2) != HAL_OK) {
        errorStatus_ |= 0x01; // 初始化错误
        return false;
    }
    
    // 启用接收中断
    __HAL_UART_ENABLE_IT(&huart2, UART_IT_RXNE);
    
    return true;
}

// 发送HEX数据
bool RS485::sendHex(const uint8_t* data, uint16_t length)
{
    if (data == nullptr || length == 0) {
        return false;
    }
    
    // 设置为发送模式（如果有方向控制引脚）
    setTransmitMode();
    
    // 发送数据
    HAL_StatusTypeDef status = HAL_UART_Transmit(&huart2, const_cast<uint8_t*>(data), length, 1000);
    
    // 等待发送完成
    if (status == HAL_OK) {
        if (!waitForTransmitComplete(1000)) {
            errorStatus_ |= 0x02; // 发送超时错误
            return false;
        }
    } else {
        errorStatus_ |= 0x04; // 发送错误
        return false;
    }
    
    // 设置为接收模式（如果有方向控制引脚）
    setReceiveMode();
    
    // 更新统计
    txBytesCount_ += length;
    
    // 调用发送完成回调
    if (txCompleteCallback_ != nullptr) {
        txCompleteCallback_();
    }
    
    return true;
}

// 发送HEX数据（使用vector）
bool RS485::sendHex(const std::vector<uint8_t>& data)
{
    if (data.empty()) {
        return false;
    }
    
    return sendHex(data.data(), static_cast<uint16_t>(data.size()));
}

// 接收HEX数据（阻塞式）
bool RS485::receiveHex(uint8_t* buffer, uint16_t bufferSize, uint16_t* receivedLength, uint32_t timeout)
{
    if (buffer == nullptr || bufferSize == 0) {
        return false;
    }
    
    // 接收数据
    HAL_StatusTypeDef status = HAL_UART_Receive(&huart2, buffer, bufferSize, timeout);
    
    if (status == HAL_OK) {
        if (receivedLength != nullptr) {
            *receivedLength = bufferSize;
        }
        
        // 更新统计
        rxBytesCount_ += bufferSize;
        
        // 调用接收完成回调
        if (rxCompleteCallback_ != nullptr) {
            rxCompleteCallback_(buffer, bufferSize);
        }
        
        return true;
    } else if (status == HAL_TIMEOUT) {
        errorStatus_ |= 0x08; // 接收超时错误
        return false;
    } else {
        errorStatus_ |= 0x10; // 接收错误
        return false;
    }
}

// 接收HEX数据（阻塞式，使用vector）
bool RS485::receiveHex(std::vector<uint8_t>& data, uint32_t timeout)
{
    // 先检查是否有数据可读
    if (!available()) {
        return false;
    }
    
    // 尝试接收一个字节来获取数据长度
    uint8_t tempBuffer[256];
    uint16_t receivedLength = 0;
    
    // 使用非阻塞方式接收，最多256字节
    if (receiveHex(tempBuffer, sizeof(tempBuffer), &receivedLength, timeout)) {
        data.assign(tempBuffer, tempBuffer + receivedLength);
        return true;
    }
    
    return false;
}

// 检查是否有数据可读
bool RS485::available()
{
    return __HAL_UART_GET_FLAG(&huart2, UART_FLAG_RXNE) != RESET;
}

// 清空接收缓冲区
void RS485::flush()
{
    // 简单实现：读取所有可用数据并丢弃
    uint8_t temp;
    while (available()) {
        HAL_UART_Receive(&huart2, &temp, 1, 1);
    }
}

// 设置发送完成回调
void RS485::setTxCompleteCallback(void (*callback)(void))
{
    txCompleteCallback_ = callback;
}

// 设置接收完成回调
void RS485::setRxCompleteCallback(void (*callback)(const uint8_t*, uint16_t))
{
    rxCompleteCallback_ = callback;
}

// 设置方向控制引脚
void RS485::setDirectionPin(GPIO_TypeDef* gpioPort, uint16_t gpioPin)
{
    directionPort_ = gpioPort;
    directionPin_ = gpioPin;
    
    // 初始化方向控制引脚为输出模式
    if (directionPort_ != nullptr) {
        GPIO_InitTypeDef GPIO_InitStruct = {0};
        GPIO_InitStruct.Pin = directionPin_;
        GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
        GPIO_InitStruct.Pull = GPIO_NOPULL;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
        HAL_GPIO_Init(directionPort_, &GPIO_InitStruct);
        
        // 默认设置为接收模式
        setReceiveMode();
    }
}

// 设置为发送模式
void RS485::setTransmitMode()
{
    if (directionPort_ != nullptr) {
        HAL_GPIO_WritePin(directionPort_, directionPin_, GPIO_PIN_SET);
    }
}

// 设置为接收模式
void RS485::setReceiveMode()
{
    if (directionPort_ != nullptr) {
        HAL_GPIO_WritePin(directionPort_, directionPin_, GPIO_PIN_RESET);
    }
}

// 等待发送完成
bool RS485::waitForTransmitComplete(uint32_t timeout)
{
    uint32_t startTick = HAL_GetTick();
    
    while (__HAL_UART_GET_FLAG(&huart2, UART_FLAG_TC) == RESET) {
        if ((HAL_GetTick() - startTick) > timeout) {
            return false;
        }
    }
    
    return true;
}

// 静态中断处理函数 - 发送完成
void RS485::uartTxCompleteCallback(UART_HandleTypeDef* huart)
{
    if (huart->Instance == USART2 && instance_ != nullptr) {
        // 可以在这里处理发送完成中断
    }
}

// 静态中断处理函数 - 接收完成
void RS485::uartRxCompleteCallback(UART_HandleTypeDef* huart)
{
    if (huart->Instance == USART2 && instance_ != nullptr) {
        // 可以在这里处理接收完成中断
    }
}