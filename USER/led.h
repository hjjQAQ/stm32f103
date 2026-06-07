#ifndef __LED_H
#define __LED_H

#include "stm32f10x.h"

/**
 * @brief LED 状态枚举
 */
typedef enum {
    LED_OFF = 0,
    LED_ON,
    LED_BLINKING
} LedState_t;

/**
 * @brief  初始化 PC13 LED 引脚
 * @note   PC13 在多数 STM32F103RCT6 开发板上连接用户 LED（低电平点亮）
 */
void LED_Init(void);

/**
 * @brief  LED 常亮（PC13 输出低电平）
 */
void LED_On(void);

/**
 * @brief  LED 熄灭（PC13 输出高电平）
 */
void LED_Off(void);

/**
 * @brief  LED 状态翻转
 */
void LED_Toggle(void);

/**
 * @brief  获取当前 LED 状态
 * @return LED_OFF / LED_ON / LED_BLINKING
 */
LedState_t LED_GetState(void);

/**
 * @brief  设置 LED 闪烁参数
 * @param  count: 闪烁次数，1~99
 * @retval 0: 成功，1: 参数无效
 * @note   闪烁为非阻塞式，在主循环中调用 LED_Blink_Process() 处理
 */
uint8_t LED_StartBlink(uint8_t count);

/**
 * @brief  LED 闪烁状态机处理
 * @note   必须在主循环中周期性调用，建议每 10ms 以上调用一次
 */
void LED_Blink_Process(void);

/**
 * @brief  停止闪烁，恢复 LED_OFF 状态
 */
void LED_StopBlink(void);

#endif /* __LED_H */