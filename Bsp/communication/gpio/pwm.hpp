// pwm.hpp
// Created by 22320 on 2025/12/18.
//

#ifndef FREERTOSDEMO_PWM_H
#define FREERTOSDEMO_PWM_H

#include <cstdint>
#include <tim.h>

class PWM
{
private:
    TIM_HandleTypeDef htim3;  // TIM3定时器句柄

public:
    enum PwmChannel_t
    {
        CH_ALL,
        // TIM3通道
        CH_A1,  // TIM3通道1
        CH_A2,  // TIM3通道2（禁用）
        CH_B1,  // TIM3通道3（禁用）
        CH_B2   // TIM3通道4（禁用）
    };

    explicit PWM(uint32_t _freqHzA = 10000, uint32_t _freqHzB = 10000);  // 默认频率10kHz

    void Start(PwmChannel_t _channel = CH_ALL);

    void SetDuty(PwmChannel_t _channel = CH_ALL, float _duty = 0);

};



#endif //FREERTOSDEMO_PWM_H