// main.cpp
// Created by 22320 on 2025/12/17.
//

#include "common_inc.h"

// On-board Screen, can choose from hi2c2 or hi2c0(soft i2c)
// SSD1306 oled(&hi2c0);

// 全局SSD1306_SIMPLE对象
SSD1306_SIMPLE oled;
// 链接器符号声明（用于获取Flash使用情况）
extern "C" {
    extern uint32_t _etext;     // 代码结束地址
    extern uint32_t _sidata;   // 初始化数据加载地址
}

// 全局PWM对象（10kHz频率）
PWM pwm(10000, 10000);  // 两个参数都设置为10kHz，但TIM3只使用第一个

// 全局LED对象（使用TIM3 CH1，对应PC6引脚）
LED led(pwm, PWM::CH_A1);

// 呼吸灯更新定时器
uint32_t lastBreathingUpdate = 0;
uint32_t lastBlinkUpdate = 0;


/* Thread Definitions -----------------------------------------------------*/
osThreadId_t LoopLEDTaskHandle;
void ThreadLoopLEDUpdate(void* argument)
{
    uint32_t lastUpdateTime = HAL_GetTick();
    for (;;)
    {
        // 获取当前时间
        uint32_t currentTime = HAL_GetTick();
        uint32_t elapsedTime = currentTime - lastUpdateTime;
        lastUpdateTime = currentTime;

        // 更新呼吸灯效果
        led.updateBreathing(elapsedTime);

        // 更新闪烁效果
        led.updateBlink(elapsedTime);

        // 适当延时，避免占用太多CPU
        osDelay(10);  // 10ms延时

    }
}
osThreadId_t oledTaskHandle;
void ThreadOledUpdate(void* argument)
{
    char buf[16];

    // 内存使用统计变量
    size_t freeHeapSize = 0;
    size_t usedHeapSize = 0;
    uint8_t memoryPercentage = 0;
    uint8_t ledPercentage = 0;

    // Flash使用统计变量
    uint32_t flashUsed = 0;
    uint32_t flashTotal = 64 * 1024;  // 64KB，从链接脚本中获取
    uint8_t flashPercentage = 0;

    // 进度条参数
    const uint8_t ledBarY = 10;
    const uint8_t memBarY = 20;
    const uint8_t flashBarY = 30;
    const uint8_t progressBarWidth = 128;
    const uint8_t progressBarHeight = 10;


    for (;;)
    {
        // 清屏
        oled.clear();

        // 显示标题 - 使用printf方法
        oled.setCursor(0, 0);
        oled.printf("STM32 Monitor");

        // 获取LED亮度百分比
        ledPercentage = led.getBrightnessPercentage();
        // 显示LED进度条
        oled.drawProgressBarWithText(0, ledBarY,
                                     progressBarWidth, progressBarHeight,
                                     ledPercentage, "Heart", nullptr,
                                     White, White, White);
        // 获取内存使用情况
        freeHeapSize = xPortGetFreeHeapSize();
        usedHeapSize = configTOTAL_HEAP_SIZE - freeHeapSize;
        memoryPercentage = (usedHeapSize * 100) / configTOTAL_HEAP_SIZE;
        // 显示内存使用进度条
        oled.drawProgressBarWithText(0, memBarY,
                                     progressBarWidth, progressBarHeight,
                                     memoryPercentage, "RAM", nullptr,
                                     White, White, White);
        // 获取Flash使用情况
        // _etext 是代码结束地址，从Flash起始地址(0x8000000)开始计算
        flashUsed = (uint32_t)&_etext - 0x8000000;
        flashPercentage = (flashUsed * 100) / flashTotal;
        // 显示Flash使用进度条
        oled.drawProgressBarWithText(0, flashBarY,
                                     progressBarWidth, progressBarHeight,
                                     flashPercentage, "FLASH", nullptr,
                                     White, White, White);



        // 在第50行显示大字"LOVE YOU"
        // 使用最大的字体Font_16x26，位置在(0, 50)
        oled.setCursor(30, 50);
        oled.printf("LOVE YOU", &Font_16x26);

        oled.update();

        // 适当延时，避免占用太多CPU
        osDelay(100);  // 100ms更新一次，让LED进度条更流畅
    }
}

void Main() {
    // 初始化屏幕
    // oled.Init();
    oled.init();

    // 初始化LED
    led.init();
    led.breathe(2000, 0, 100);  // 2秒周期，10%-100%亮度变化

    // Init & Run User Threads.
    const osThreadAttr_t LoopLEDTask_attributes = {
        .name = "LoopLEDTask",
        .stack_size = 2000,
        .priority = (osPriority_t) osPriorityNormal,
    };
    LoopLEDTaskHandle = osThreadNew(ThreadLoopLEDUpdate, nullptr,
                                          &LoopLEDTask_attributes);

    const osThreadAttr_t oledTask_attributes = {
        .name = "OledTask",
        .stack_size = 2000,
        .priority = (osPriority_t) osPriorityNormal,   // should >= Normal
    };
    oledTaskHandle = osThreadNew(ThreadOledUpdate, nullptr, &oledTask_attributes);
}