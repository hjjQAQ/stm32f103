#ifndef __USART1_H
#define __USART1_H

#include "stm32f10x.h"
#include <stdio.h>

/* 环形缓冲区大小，必须是 2 的幂次方便位运算，但这里用取模保持清晰 */
#define USART1_RX_BUF_SIZE      128
#define USART1_TX_BUF_SIZE      128

/**
 * @brief  初始化 USART1：GPIO + NVIC + 波特率 + 中断使能
 * @note   PA9=TX, PA10=RX, 115200bps, 8N1
 */
void USART1_Init(void);

/**
 * @brief  发送单个字符（阻塞式，用于初始化阶段验证）
 * @param  ch: 待发送字符
 */
void USART1_SendChar_Polling(uint8_t ch);

/**
 * @brief  发送字符串（阻塞式轮询，保证 printf 正常工作）
 * @param  str: 以 '\0' 结尾的字符串
 */
void USART1_SendString_Polling(const char *str);

/**
 * @brief  检查接收缓冲区是否为空
 * @return 0: 非空有数据, 1: 空
 */
uint8_t USART1_RxBuffer_IsEmpty(void);

/**
 * @brief  从接收缓冲区读取一个字节
 * @param  data: 输出数据指针
 * @return 0: 成功, 1: 缓冲区为空
 */
uint8_t USART1_RxBuffer_Read(uint8_t *data);

/**
 * @brief  向发送缓冲区写入一个字节（中断发送）
 * @param  data: 待发送字节
 * @return 0: 成功, 1: 缓冲区满
 */
uint8_t USART1_TxBuffer_Write(uint8_t data);

/**
 * @brief  启动发送中断，将缓冲区数据发出
 */
void USART1_TxBuffer_Flush(void);

/**
 * @brief  获取当前接收缓冲区中有效数据长度
 */
uint16_t USART1_RxBuffer_Count(void);

/**
 * @brief  printf 重定向所需的 fputc 实现
 */
int USART1_fputc(int ch, FILE *f);

#endif /* __USART1_H */