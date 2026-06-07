#include "command.h"
#include "usart1.h"
#include "led.h"
#include "systick.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* 命令行缓冲区 */
static char cmd_buffer[CMD_MAX_LEN];
static uint8_t cmd_index = 0;

/* 私有函数声明 */
static void CMD_Execute(void);
static void CMD_SendResponse(const char *msg);
static void CMD_Help(void);
static void CMD_Status(void);
static void CMD_LedOn(void);
static void CMD_LedOff(void);
static void CMD_LedBlink(const char *param);

/**
 * @brief  初始化命令解析模块
 */
void CMD_Init(void) {
    cmd_index = 0;
    memset(cmd_buffer, 0, sizeof(cmd_buffer));
}

/**
 * @brief  处理接收到的字符，累积命令行，执行命令
 * @note   在主循环中调用，非阻塞
 */
void CMD_Process(void) {
    uint8_t ch;
    
    // 循环读取缓冲区中所有可用字符
    while (USART1_RxBuffer_Read(&ch) == 0) {
        // 丢弃 \r，只认 \n 作为行结束（兼容 \r\n 和 \n）
        if (ch == '\r') {
            continue;
        }
        
        // 检测到行结束
        if (ch == '\n') {
            if (cmd_index > 0) {
                cmd_buffer[cmd_index] = '\0';  // 字符串结束符
                CMD_Execute();                  // 执行命令
                cmd_index = 0;                  // 重置索引
                memset(cmd_buffer, 0, sizeof(cmd_buffer));
            }
            continue;
        }
        
        // 普通字符，存入缓冲区
        if (cmd_index < CMD_MAX_LEN - 1) {
            cmd_buffer[cmd_index] = (char)ch;
            cmd_index++;
        } else {
            // 缓冲区溢出，清空并提示错误
            cmd_index = 0;
            memset(cmd_buffer, 0, sizeof(cmd_buffer));
            CMD_SendResponse("Error: Command too long\r\n");
        }
    }
}

/**
 * @brief  发送响应字符串
 */
static void CMD_SendResponse(const char *msg) {
    USART1_SendString_Polling(msg);
}

/**
 * @brief  执行解析后的命令
 */
static void CMD_Execute(void) {
    // 提取命令（第一个单词）
    char *cmd = cmd_buffer;
    char *param = NULL;
    
    // 查找第一个空格，分割命令和参数
    char *space = strchr(cmd_buffer, ' ');
    if (space != NULL) {
        *space = '\0';       // 截断命令
        param = space + 1;   // 参数从空格后开始
    }
    
    // 命令匹配
    if (strcmp(cmd, "LED") == 0) {
        if (param == NULL) {
            CMD_SendResponse("Error: Missing LED subcommand (ON/OFF/BLINK)\r\n");
            return;
        }
        if (strcmp(param, "ON") == 0) {
            CMD_LedOn();
        } else if (strcmp(param, "OFF") == 0) {
            CMD_LedOff();
        } else if (strncmp(param, "BLINK ", 6) == 0) {
            CMD_LedBlink(param + 6);
        } else {
            CMD_SendResponse("Error: Unknown LED command. Use ON, OFF, or BLINK n\r\n");
        }
    } else if (strcmp(cmd, "STATUS") == 0) {
        CMD_Status();
    } else if (strcmp(cmd, "HELP") == 0) {
        CMD_Help();
    } else {
        CMD_SendResponse("Error: Unknown command. Type HELP for usage.\r\n");
    }
}

/**
 * @brief  LED ON 命令
 */
static void CMD_LedOn(void) {
    LED_On();
    CMD_SendResponse("LED is ON\r\n");
}

/**
 * @brief  LED OFF 命令
 */
static void CMD_LedOff(void) {
    LED_Off();
    CMD_SendResponse("LED is OFF\r\n");
}

/**
 * @brief  LED BLINK n 命令
 * @param  param: 参数字符串（应为 "n"）
 */
static void CMD_LedBlink(const char *param) {
    // 跳过前导空格
    while (*param == ' ') param++;
    
    if (*param == '\0') {
        CMD_SendResponse("Error: Missing blink count\r\n");
        return;
    }
    
    // 检查是否为纯数字
    const char *p = param;
    while (*p != '\0') {
        if (*p < '0' || *p > '9') {
            CMD_SendResponse("Error: Blink count must be a number (1-99)\r\n");
            return;
        }
        p++;
    }
    
    int count = atoi(param);
    if (count <= 0 || count > 99) {
        CMD_SendResponse("Error: Blink count must be 1-99\r\n");
        return;
    }
    
    if (LED_StartBlink((uint8_t)count) == 0) {
        char buf[32];
        snprintf(buf, sizeof(buf), "Blinking %d times...\r\n", count);
        CMD_SendResponse(buf);
    } else {
        CMD_SendResponse("Error: Failed to start blinking\r\n");
    }
}

/**
 * @brief  STATUS 命令
 */
static void CMD_Status(void) {
    char buf[64];
    const char *state_str;
    
    switch (LED_GetState()) {
        case LED_ON:       state_str = "ON";       break;
        case LED_OFF:      state_str = "OFF";      break;
        case LED_BLINKING: state_str = "BLINKING"; break;
        default:           state_str = "UNKNOWN";  break;
    }
    
    snprintf(buf, sizeof(buf), "LED:%s, Tick:%lu\r\n", state_str, (unsigned long)GetTick());
    CMD_SendResponse(buf);
}

/**
 * @brief  HELP 命令
 */
static void CMD_Help(void) {
    CMD_SendResponse("=== STM32F103 Command Shell ===\r\n");
    CMD_SendResponse("LED ON          - Turn LED on\r\n");
    CMD_SendResponse("LED OFF         - Turn LED off\r\n");
    CMD_SendResponse("LED BLINK n     - Blink n times (1-99), non-blocking\r\n");
    CMD_SendResponse("STATUS          - Show LED state and system tick\r\n");
    CMD_SendResponse("HELP            - Show this help\r\n");
    CMD_SendResponse("===============================\r\n");
}