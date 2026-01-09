//pwm.cpp
// Created by 22320 on 2025/12/18.
// Modified for TIM3 configuration
//

#include "pwm.hpp"

PWM::PWM(uint32_t _freqHzA, uint32_t _freqHzB)
{
    // 根据TIM3配置：PSC=71, ARR=99, 频率=10kHz
    // 系统时钟假设为72MHz
    // 定时器时钟 = 72MHz / (PSC+1) = 72MHz / 72 = 1MHz
    // PWM频率 = 定时器时钟 / (ARR+1) = 1MHz / 100 = 10kHz
    
    // 限制频率范围
    if (_freqHzA > 10000) _freqHzA = 10000;  // 最大10kHz
    else if (_freqHzA < 10) _freqHzA = 10;    // 最小10Hz
    
    if (_freqHzB > 10000) _freqHzB = 10000;
    else if (_freqHzB < 10) _freqHzB = 10;

    TIM_OC_InitTypeDef sConfigOC = {0};

    // TIM3配置（根据您的设置）
    htim3.Instance = TIM3;
    htim3.Init.Prescaler = 71;  // PSC = 72-1，分频后时钟=1MHz
    htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim3.Init.Period = 99;     // ARR = 100-1，PWM频率=10kHz
    htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;  // CKD：无分频
    htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;  // 自动重装载预装载：禁用
    htim3.Init.RepetitionCounter = 0;  // 重复计数器（高级定时器用）
    
    if (HAL_TIM_PWM_Init(&htim3) != HAL_OK)
    {
        Error_Handler();
    }
    
    // 通道1配置（PWM生成，根据您的设置）
    sConfigOC.OCMode = TIM_OCMODE_PWM1;
    sConfigOC.Pulse = 0;  // 初始脉冲宽度为0，占空比0%
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;  // 通道极性：高电平
    sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;   // 快速模式：禁用
    sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
    sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
    
    // 只配置通道1（根据您的设置：通道1启用，其他通道禁用）
    if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
    {
        Error_Handler();
    }
    
    HAL_TIM_MspPostInit(&htim3);

    // 注意：根据您的配置，通道2、3、4都是禁用的，所以不配置它们
}

void PWM::Start(PWM::PwmChannel_t _channel)
{
    switch (_channel)
    {
        case CH_A1:
            TIM3->CCR1 = 0;  // 初始占空比0%
            HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
            break;
        case CH_A2:
            // 通道2禁用，不执行任何操作
            break;
        case CH_B1:
            // 通道3禁用，不执行任何操作
            break;
        case CH_B2:
            // 通道4禁用，不执行任何操作
            break;
        case CH_ALL:
            TIM3->CCR1 = 0;  // 初始占空比0%
            HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
            // 其他通道禁用，不启动
            break;
    }
}

void PWM::SetDuty(PWM::PwmChannel_t _channel, float _duty)
{
    if (_duty > 1) _duty = 1;
    else if (_duty < 0) _duty = 0;

    // 根据ARR=99计算CCR值
    auto ccr = static_cast<uint32_t>(100 * _duty);  // ARR+1 = 100

    switch (_channel)
    {
        case CH_A1:
            TIM3->CCR1 = ccr;
            break;
        case CH_A2:
            // 通道2禁用，不设置
            break;
        case CH_B1:
            // 通道3禁用，不设置
            break;
        case CH_B2:
            // 通道4禁用，不设置
            break;
        case CH_ALL:
            TIM3->CCR1 = ccr;
            // 其他通道禁用，不设置
            break;
    }
}