// led.hpp
// Created by 22320 on 2025/12/18.
// Modified to use PWM class for LED control
//

#ifndef FREERTOSDEMO_LED_H
#define FREERTOSDEMO_LED_H

#include "../communication/gpio/pwm.hpp"
#include <cstdint>

class LED {
public:
    /**
     * @brief LED构造函数
     * @param pwm PWM对象引用
     * @param channel PWM通道（使用PWM::PwmChannel_t）
     */
    explicit LED(PWM& pwm, PWM::PwmChannel_t channel = PWM::CH_A1);

    /**
     * @brief 初始化LED
     */
    void init();

    /**
     * @brief 开启LED（默认50%亮度）
     */
    void on();

    /**
     * @brief 关闭LED
     */
    void off();

    /**
     * @brief 设置LED亮度
     * @param duty 占空比（0.0到1.0）
     */
    void setBrightness(float duty);

    /**
     * @brief 设置LED亮度百分比
     * @param percentage 百分比（0到100）
     */
    void setBrightnessPercentage(uint8_t percentage);

    /**
     * @brief 呼吸灯效果
     * @param period 呼吸周期（毫秒）
     * @param minBrightness 最小亮度百分比
     * @param maxBrightness 最大亮度百分比
     */
    void breathe(uint32_t period = 2000,
                 uint8_t minBrightness = 10,
                 uint8_t maxBrightness = 100);

    /**
     * @brief 停止呼吸灯效果
     */
    void stopBreathe();

    /**
     * @brief 更新呼吸灯效果（需要在主循环中调用）
     * @param elapsedTime 经过的时间（毫秒）
     */
    void updateBreathing(uint32_t elapsedTime);

    /**
     * @brief 获取当前亮度
     * @return 当前亮度（0.0到1.0）
     */
    float getBrightness() const;

    /**
     * @brief 获取当前亮度百分比
     * @return 亮度百分比（0到100）
     */
    uint8_t getBrightnessPercentage() const;

    /**
     * @brief 检查LED是否开启
     * @return true如果LED开启
     */
    bool isOn() const;

    /**
     * @brief 检查是否在呼吸模式
     * @return true如果在呼吸模式
     */
    bool isBreathing() const;

    /**
     * @brief 简单的闪烁功能
     * @param onTime 亮的时间（毫秒）
     * @param offTime 灭的时间（毫秒）
     * @param brightness 亮度百分比
     */
    void blink(uint32_t onTime, uint32_t offTime, uint8_t brightness = 50);

    /**
     * @brief 更新闪烁功能（需要在主循环中调用）
     * @param currentTime 当前时间（毫秒）
     */
    void updateBlink(uint32_t currentTime);

private:
    PWM& m_pwm;                    // PWM对象引用
    PWM::PwmChannel_t m_channel;   // PWM通道
    float m_currentBrightness;     // 当前亮度（0.0-1.0）
    bool m_isOn;                   // 是否开启
    bool m_isBreathing;            // 是否在呼吸模式

    // 呼吸灯参数
    uint32_t m_breathingPeriod;    // 呼吸周期
    uint8_t m_minBrightness;       // 最小亮度百分比
    uint8_t m_maxBrightness;       // 最大亮度百分比
    uint32_t m_breathingPhase;     // 呼吸相位

    // 闪烁参数
    bool m_isBlinking;             // 是否在闪烁模式
    uint32_t m_blinkOnTime;        // 亮的时间
    uint32_t m_blinkOffTime;       // 灭的时间
    uint8_t m_blinkBrightness;     // 闪烁亮度
    uint32_t m_lastBlinkToggle;    // 上次切换时间
    bool m_blinkState;             // 当前闪烁状态
};

#endif //FREERTOSDEMO_LED_H