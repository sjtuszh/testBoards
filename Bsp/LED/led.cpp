// led.cpp
// Created by 22320 on 2025/12/18.
// Modified to use PWM class for LED control
//

#include "led.hpp"
#include <cmath>
#include "main.h"  // 包含HAL_GetTick()

// 构造函数实现
LED::LED(PWM& pwm, PWM::PwmChannel_t channel)
    : m_pwm(pwm),
      m_channel(channel),
      m_currentBrightness(0.0f),
      m_isOn(false),
      m_isBreathing(false),
      m_breathingPeriod(2000),
      m_minBrightness(10),
      m_maxBrightness(100),
      m_breathingPhase(0),
      m_isBlinking(false),
      m_blinkOnTime(500),
      m_blinkOffTime(500),
      m_blinkBrightness(50),
      m_lastBlinkToggle(0),
      m_blinkState(false) {
}

// 初始化LED
void LED::init() {
    // 初始化PWM通道
    m_pwm.Start(m_channel);

    // 初始状态：关闭
    off();

    m_currentBrightness = 0.0f;
    m_isOn = false;
    m_isBreathing = false;
    m_isBlinking = false;
    m_breathingPhase = 0;
    m_lastBlinkToggle = HAL_GetTick();
}

// 开启LED（默认50%亮度）
void LED::on() {
    setBrightnessPercentage(50);
}

// 关闭LED
void LED::off() {
    setBrightness(0.0f);
}

// 修改 setBrightness 函数，避免在呼吸模式下停止呼吸
void LED::setBrightness(float duty) {
    // 限制亮度范围
    if (duty < 0.0f) duty = 0.0f;
    if (duty > 1.0f) duty = 1.0f;

    m_currentBrightness = duty;
    m_isOn = (duty > 0.0f);

    // 使用PWM类设置占空比
    m_pwm.SetDuty(m_channel, duty);

    // 只有在非呼吸模式下才停止闪烁模式
    // 呼吸模式下，updateBreathing会不断调用setBrightness，所以不能在这里停止呼吸模式
    if (duty > 0.0f && !m_isBreathing) {
        m_isBlinking = false;
    }
}

// 设置LED亮度百分比
void LED::setBrightnessPercentage(uint8_t percentage) {
    if (percentage > 100) percentage = 100;

    float duty = static_cast<float>(percentage) / 100.0f;
    setBrightness(duty);
}

// 呼吸灯效果
void LED::breathe(uint32_t period, uint8_t minBrightness, uint8_t maxBrightness) {
    m_isBreathing = true;
    m_isBlinking = false;  // 停止闪烁模式
    m_breathingPeriod = period;
    m_minBrightness = minBrightness;
    m_maxBrightness = maxBrightness;
    m_breathingPhase = 0;

    // 确保LED是开启状态
    if (!m_isOn) {
        m_isOn = true;
    }
}

// 停止呼吸灯效果
void LED::stopBreathe() {
    m_isBreathing = false;
    // 保持当前亮度
}

// 更新呼吸灯效果
void LED::updateBreathing(uint32_t elapsedTime) {
    if (!m_isBreathing) return;

    // 更新相位
    m_breathingPhase += elapsedTime;
    if (m_breathingPhase >= m_breathingPeriod) {
        m_breathingPhase -= m_breathingPeriod;
    }

    // 计算当前相位对应的亮度（使用正弦波）
    float phase = (2.0f * M_PI * m_breathingPhase) / m_breathingPeriod;
    float sineValue = (sinf(phase) + 1.0f) / 2.0f;  // 0到1的范围

    // 映射到亮度范围
    uint8_t brightness = m_minBrightness +
                         static_cast<uint8_t>((m_maxBrightness - m_minBrightness) * sineValue);

    // 设置亮度
    setBrightnessPercentage(brightness);
}

// 获取当前亮度
float LED::getBrightness() const {
    return m_currentBrightness;
}

// 获取当前亮度百分比
uint8_t LED::getBrightnessPercentage() const {
    return static_cast<uint8_t>(m_currentBrightness * 100.0f);
}

// 检查LED是否开启
bool LED::isOn() const {
    return m_isOn;
}

// 检查是否在呼吸模式
bool LED::isBreathing() const {
    return m_isBreathing;
}

// 简单的闪烁功能
void LED::blink(uint32_t onTime, uint32_t offTime, uint8_t brightness) {
    m_isBlinking = true;
    m_isBreathing = false;  // 停止呼吸模式
    m_blinkOnTime = onTime;
    m_blinkOffTime = offTime;
    m_blinkBrightness = brightness;
    m_lastBlinkToggle = HAL_GetTick();
    m_blinkState = false;  // 初始状态：灭

    // 初始状态：关闭
    off();
}

// 更新闪烁功能
void LED::updateBlink(uint32_t currentTime) {
    if (!m_isBlinking) return;

    uint32_t elapsed = currentTime - m_lastBlinkToggle;

    if (m_blinkState) {
        // 当前是亮的状态
        if (elapsed >= m_blinkOnTime) {
            // 切换到灭的状态
            off();
            m_blinkState = false;
            m_lastBlinkToggle = currentTime;
        }
    } else {
        // 当前是灭的状态
        if (elapsed >= m_blinkOffTime) {
            // 切换到亮的状态
            setBrightnessPercentage(m_blinkBrightness);
            m_blinkState = true;
            m_lastBlinkToggle = currentTime;
        }
    }
}
