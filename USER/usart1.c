#include "usart1.h"

/* 接收环形缓冲区 */
static volatile uint8_t rx_buffer[USART1_RX_BUF_SIZE];
static volatile uint16_t rx_head = 0;  // 中断写入位置
static volatile uint16_t rx_tail = 0;  // 主循环读取位置

/**
 * @brief  初始化 USART1：GPIO + NVIC + 波特率 + RXNE 中断
 * @note   PA9=TX, PA10=RX, 115200bps, 8N1
 */
void USART1_Init(void) {
    // 1. 使能 GPIOA 和 USART1 时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1 | RCC_APB2Periph_GPIOA, ENABLE);
    
    // 2. 配置 PA9 (TX) 为复用推挽输出
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    // 3. 配置 PA10 (RX) 为浮空输入
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    // 4. 配置 USART1 参数
    USART_InitTypeDef USART_InitStructure;
    USART_InitStructure.USART_BaudRate = 115200;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_Init(USART1, &USART_InitStructure);
    
    // 5. 配置 NVIC：USART1 全局中断
    NVIC_InitTypeDef NVIC_InitStructure;
    NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;  // 抢占优先级 2
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;         // 子优先级 0
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    
    // 6. 使能 USART1 接收中断（RXNE: 接收数据寄存器非空）
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
    
    // 7. 使能 USART1
    USART_Cmd(USART1, ENABLE);
}

/**
 * @brief  轮询方式发送单个字符
 * @param  ch: 待发送字符
 * @note   阻塞直到 TXE=1（发送数据寄存器空）
 */
void USART1_SendChar_Polling(uint8_t ch) {
    USART_SendData(USART1, (uint16_t)ch);
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
}

/**
 * @brief  轮询方式发送字符串
 * @param  str: 以 '\0' 结尾的 C 字符串
 */
void USART1_SendString_Polling(const char *str) {
    while (*str != '\0') {
        USART1_SendChar_Polling((uint8_t)*str);
        str++;
    }
}

/**
 * @brief  printf 重定向函数
 * @note   供 retarget 使用，底层调用轮询发送
 */
int USART1_fputc(int ch, FILE *f) {
    (void)f;  // 避免未使用参数警告
    USART1_SendChar_Polling((uint8_t)ch);
    return ch;
}

/**
 * @brief  检查接收缓冲区是否为空
 * @return 1: 空, 0: 有数据
 */
uint8_t USART1_RxBuffer_IsEmpty(void) {
    return (rx_head == rx_tail) ? 1 : 0;
}

/**
 * @brief  获取接收缓冲区中当前数据量
 * @note   正确处理回绕情况
 */
uint16_t USART1_RxBuffer_Count(void) {
    uint16_t head = rx_head;
    uint16_t tail = rx_tail;
    return (head >= tail) ? (head - tail) : (head + USART1_RX_BUF_SIZE - tail);
}

/**
 * @brief  从接收缓冲区读取一个字节
 * @param  data: 输出参数，读取到的字节
 * @return 0: 成功, 1: 缓冲区为空
 */
uint8_t USART1_RxBuffer_Read(uint8_t *data) {
    if (rx_head == rx_tail) {
        return 1;  // 缓冲区空
    }
    
    *data = (uint8_t)rx_buffer[rx_tail];
    rx_tail = (rx_tail + 1) % USART1_RX_BUF_SIZE;
    return 0;
}

/**
 * @brief  向发送缓冲区写入（当前版本直接轮询发出，保证即时响应）
 * @param  data: 待发送字节
 * @return 0: 成功
 */
uint8_t USART1_TxBuffer_Write(uint8_t data) {
    USART1_SendChar_Polling(data);
    return 0;
}

/**
 * @brief  刷新发送缓冲区（当前轮询模式无需额外操作）
 */
void USART1_TxBuffer_Flush(void) {
    // 轮询发送模式下，数据已立即发出
}

/**
 * @brief  USART1 全局中断服务函数
 * @note   处理 RXNE 中断：将接收到的字节存入环形缓冲区
 */
void USART1_IRQHandler(void) {
    // 检查 RXNE 中断标志
    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET) {
        // 读取数据寄存器，自动清除 RXNE 标志
        uint8_t ch = (uint8_t)USART_ReceiveData(USART1);
        
        // 计算下一个写入位置
        uint16_t next_head = (rx_head + 1) % USART1_RX_BUF_SIZE;
        
        // 仅当缓冲区未满时才写入（满了则丢弃该字节）
        if (next_head != rx_tail) {
            rx_buffer[rx_head] = ch;
            rx_head = next_head;
        }
    }
}