#ifndef __SYSTICK_H
#define __SYSTICK_H

#include "stm32f10x.h"

/**
 * @brief  初始化 SysTick，配置为每 1ms 产生一次中断
 * @note   假设系统时钟为 72MHz
 */
void SysTick_Init(void);

/**
 * @brief  获取自启动以来的毫秒数
 * @return 毫秒计数值，32位无符号，约49.7天后溢出
 */
uint32_t GetTick(void);

/**
 * @brief  非阻塞延时函数
 * @param  ms: 延时毫秒数
 * @note   使用 GetTick() 差值判断，不占用 CPU 空转
 */
void Delay_ms(uint32_t ms);

#endif /* __SYSTICK_H */