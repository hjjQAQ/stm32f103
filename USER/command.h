#ifndef __COMMAND_H
#define __COMMAND_H

#include "stm32f10x.h"

/* 命令行最大长度 */
#define CMD_MAX_LEN     64

/**
 * @brief  初始化命令解析模块
 */
void CMD_Init(void);

/**
 * @brief  从 USART1 接收缓冲区读取并解析命令
 * @note   必须在主循环中周期性调用
 */
void CMD_Process(void);

#endif /* __COMMAND_H */