//
// Created by 22320 on 2025/12/18.
//

#ifndef FREERTOSDEMO_COMMON_INC_H
#define FREERTOSDEMO_COMMON_INC_H

#include "FreeRTOS.h"
#include "FreeRTOSConfig.h"
#include "task.h"
#include "main.h"
#include "tim.h"
#include "ssd1306.h"
#include "ssd1306_fonts.h"
#ifdef __cplusplus
extern "C"{
#endif

#include "cmsis_os.h"
    void Main();


#ifdef __cplusplus
}
/* C++ code */
#include "led.hpp"
#include "pwm.hpp"
#include "SSD1306_SIMPLE.hpp"
#include "485.hpp"

#endif

#endif //FREERTOSDEMO_COMMON_INC_H