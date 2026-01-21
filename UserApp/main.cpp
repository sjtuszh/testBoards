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

// 全局RS485对象
RS485 rs485;

// 485通信缓冲区
std::vector<uint8_t> rs485RxBuffer;
std::vector<uint8_t> rs485TxBuffer;

// 485通信统计
uint32_t rs485RxCount = 0;
uint32_t rs485TxCount = 0;


// 测试数据发送相关变量
uint32_t lastTestDataSendTime = 0;
const uint32_t TEST_DATA_INTERVAL = 50;  // 发送间隔1秒（1000ms）
const std::vector<uint8_t> TEST_DATA = {0x01, 0x03, 0x00, 0x00, 0x00, 0x02, 0xC4, 0x0B};  // 示例Modbus查询帧


// 全局PWM对象（10kHz频率）
PWM pwm(10000, 10000);  // 两个参数都设置为10kHz，但TIM3只使用第一个

// 全局LED对象（使用TIM3 CH1，对应PC6引脚）
LED led(pwm, PWM::CH_A1);

// 呼吸灯更新定时器
uint32_t lastBreathingUpdate = 0;
uint32_t lastBlinkUpdate = 0;


/* Thread Definitions -----------------------------------------------------*/
osThreadId_t rs485TaskHandle;
// 处理接收到的485数据
void processRS485Data(const std::vector<uint8_t>& data)
{
    // 这里实现您的数据处理逻辑
    // 例如：解析Modbus协议、响应命令等

    // 示例：简单的回显功能
    if (!data.empty()) {
        // 将接收到的数据原样发回（回显）
        rs485TxBuffer = data;

        // 或者根据协议进行响应
        // 例如：如果是Modbus查询，构造响应帧
    }
}

// 发送485数据（供其他线程调用）
bool sendRS485Data(const uint8_t* data, uint16_t length)
{
    if (data == nullptr || length == 0) {
        return false;
    }

    // 将数据复制到发送缓冲区
    rs485TxBuffer.assign(data, data + length);
    return true;
}

// 发送485数据（使用vector）
bool sendRS485Data(const std::vector<uint8_t>& data)
{
    if (data.empty()) {
        return false;
    }

    rs485TxBuffer = data;
    return true;
}

void ThreadRS485Communication(void* argument)
{
    // 初始化485通信
    if (!rs485.init(9600)) {
        // 初始化失败，可以在这里处理错误
        // 例如：设置错误标志、记录日志等
    }

    // 如果需要方向控制引脚，可以在这里设置
    // 例如：rs485.setDirectionPin(GPIOA, GPIO_PIN_4);

    // 设置接收完成回调（可选）
    rs485.setRxCompleteCallback([](const uint8_t* data, uint16_t length) {
        // 这里可以处理接收到的数据
        // 例如：解析协议、更新状态等
    });

    // 主循环
    for (;;)
    {
        // 检查是否有数据可读
        if (rs485.available()) {
            // 接收数据
            if (rs485.receiveHex(rs485RxBuffer, 50)) { // 50ms超时
                rs485RxCount += rs485RxBuffer.size();

                // 处理接收到的数据
                processRS485Data(rs485RxBuffer);

                // 清空接收缓冲区，准备接收下一帧数据
                rs485RxBuffer.clear();
            }
        }

        // 检查是否需要发送数据
        if (!rs485TxBuffer.empty()) {
            // 发送数据
            if (rs485.sendHex(rs485TxBuffer)) {
                rs485TxCount += rs485TxBuffer.size();
                rs485TxBuffer.clear(); // 清空发送缓冲区
            }
        }

        // 定时发送测试数据
        uint32_t currentTime = HAL_GetTick();
        if (currentTime - lastTestDataSendTime >= TEST_DATA_INTERVAL) {
            lastTestDataSendTime = currentTime;

            // 将测试数据放入发送缓冲区
            rs485TxBuffer = TEST_DATA;

            // 可以在这里添加调试信息
            // printf("Sending test data at %lu ms\n", currentTime);
        }

        // 适当延时，避免占用太多CPU
        osDelay(10);  // 10ms延时
    }
}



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

    // 485通信统计显示位置
    const uint8_t rs485BarY = 40;  // 在Flash进度条下面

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
        oled.printf("STM32F4 Monitor");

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

        // 显示485通信状态
        uint8_t rs485Status = 0;
        if (rs485.getErrorStatus() == 0) {
            oled.setCursor(0, 40);
            oled.printf("485 GOOD", &Font_16x26);
        } else {
            oled.setCursor(0, 40);
            oled.printf("485 ERRO", &Font_16x26);
        }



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
    // 创建485通信线程
    const osThreadAttr_t rs485Task_attributes = {
        .name = "RS485Task",
        .stack_size = 2048,  // 根据需求调整栈大小
        .priority = (osPriority_t) osPriorityNormal,  // 优先级
    };
    rs485TaskHandle = osThreadNew(ThreadRS485Communication, nullptr, &rs485Task_attributes);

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