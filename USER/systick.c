#include "systick.h"

static volatile uint32_t sys_tick_counter = 0;

/**
 * @brief  SysTick 中断服务函数
 * @note   每 1ms 进入一次，递增全局计数器
 */
void SysTick_Handler(void) {
    sys_tick_counter++;
}

/**
 * @brief  初始化 SysTick 为 1ms 中断
 * @note   使用 HCLK/8 = 9MHz 作为 SysTick 时钟源
 *         RELOAD = 9000 - 1 = 8999，即 9000 / 9MHz = 1ms
 */
void SysTick_Init(void) {
    // 配置 SysTick 为 1ms 中断，时钟源 HCLK/8
    // SysTick_CLKSource_HCLK_Div8: 72MHz / 8 = 9MHz
    if (SysTick_Config(SystemCoreClock / 8000)) {
        // 如果 RELOAD 值超出范围，进入死循环提示错误
        while (1);
    }
    
    // 明确设置时钟源为 HCLK/8（某些库版本默认值可能不同）
    SysTick_CLKSourceConfig(SysTick_CLKSource_HCLK_Div8);
}

/**
 * @brief  获取当前系统 Tick 值（毫秒）
 */
uint32_t GetTick(void) {
    return sys_tick_counter;
}

/**
 * @brief  非阻塞延时
 * @param  ms: 需要延时的毫秒数
 */
void Delay_ms(uint32_t ms) {
    uint32_t tick_start = GetTick();
    // 等待直到时间差达到 ms
    // 利用无符号数溢出特性，即使 sys_tick_counter 回绕也能正确计算
    while ((GetTick() - tick_start) < ms) {
        // 空转等待，但可被中断打断
    }
}