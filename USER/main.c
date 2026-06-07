#include "stm32f10x.h"
#include <stdio.h>

#include "systick.h"
#include "led.h"
#include "usart1.h"
#include "command.h"

/**
 * @brief  printf 重定向到 USART1
 * @note   底层调用 usart1.c 中的轮询发送函数
 */
int fputc(int ch, FILE *f) {
    (void)f;
    USART1_SendChar_Polling((uint8_t)ch);
    return ch;
}

/**
 * @brief  main 函数入口
 * @note   任务：Task-1 USART1 命令行交互系统
 */
int main(void) {
    /* ====== 第 1 步：初始化所有外设 ====== */
    
    // 初始化 LED（PC13 推挽输出）
    LED_Init();
    
    // 初始化 SysTick（1ms 定时中断）
    SysTick_Init();
    
    // 初始化 USART1（必须先初始化，后续 printf 依赖它）
    USART1_Init();
    
    // 初始化命令解析器
    CMD_Init();
    
    /* ====== 第 2 步：上电自检与欢迎信息 ====== */
    
    // Echo 测试：验证 USART1 硬件通路正常
    USART1_SendString_Polling("Echo test: ");
    USART1_SendChar_Polling('A');
    USART1_SendChar_Polling('B');
    USART1_SendString_Polling(" OK\r\n");
    
    // 使用 printf 输出欢迎信息
    printf("STM32F103 Command System Ready\r\n");
    printf("Type HELP for commands\r\n");
    
    /* ====== 第 3 步：主循环（非阻塞式） ====== */
    while (1) {
        // 处理串口接收的命令（非阻塞，检查环形缓冲区）
        CMD_Process();
        
        // 处理 LED 闪烁状态机（非阻塞）
        LED_Blink_Process();
        
        // 主循环可以加入更多周期性任务
        // 例如：ADC 采样、传感器读取等
    }
}