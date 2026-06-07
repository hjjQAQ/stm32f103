#include "led.h"
#include "systick.h"

/* LED 引脚定义：PC13 */
#define LED_GPIO_PORT       GPIOC
#define LED_GPIO_PIN        GPIO_Pin_13
#define LED_GPIO_CLK        RCC_APB2Periph_GPIOC

/* LED 闪烁周期定义：500ms 亮，500ms 灭 */
#define LED_BLINK_PERIOD_ON     500
#define LED_BLINK_PERIOD_OFF    500

/* LED 状态机私有变量 */
static LedState_t led_state = LED_OFF;
static uint8_t    led_blink_remaining = 0;  // 剩余闪烁次数
static uint32_t   led_blink_tick = 0;       // 上次状态切换时刻
static uint8_t    led_blink_phase = 0;      // 0: 灭->亮, 1: 亮->灭

/**
 * @brief  初始化 PC13 为推挽输出
 */
void LED_Init(void) {
    RCC_APB2PeriphClockCmd(LED_GPIO_CLK, ENABLE);
    
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = LED_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;    // 推挽输出
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_GPIO_PORT, &GPIO_InitStructure);
    
    LED_Off();  // 初始状态：熄灭
}

/**
 * @brief  LED 常亮（低电平点亮）
 */
void LED_On(void) {
    GPIO_ResetBits(LED_GPIO_PORT, LED_GPIO_PIN);
    led_state = LED_ON;
    led_blink_remaining = 0;  // 清除闪烁状态
}

/**
 * @brief  LED 熄灭（高电平熄灭）
 */
void LED_Off(void) {
    GPIO_SetBits(LED_GPIO_PORT, LED_GPIO_PIN);
    led_state = LED_OFF;
    led_blink_remaining = 0;
}

/**
 * @brief  翻转 LED 状态
 */
void LED_Toggle(void) {
    LED_GPIO_PORT->ODR ^= LED_GPIO_PIN;
}

/**
 * @brief  获取 LED 当前状态
 */
LedState_t LED_GetState(void) {
    return led_state;
}

/**
 * @brief  启动非阻塞闪烁
 * @param  count: 闪烁次数（一次闪烁 = 亮+灭）
 */
uint8_t LED_StartBlink(uint8_t count) {
    if (count == 0 || count > 99) {
        return 1;  // 参数无效
    }
    
    led_state = LED_BLINKING;
    led_blink_remaining = count;
    led_blink_phase = 0;        // 从"灭"开始，先亮
    led_blink_tick = GetTick();
    
    LED_On();  // 先点亮
    return 0;
}

/**
 * @brief  停止闪烁
 */
void LED_StopBlink(void) {
    LED_Off();
}

/**
 * @brief  LED 闪烁状态机（必须在主循环调用）
 * 
 * 状态机逻辑：
 * 1. 初始状态 LED_OFF/LED_ON，不做任何事
 * 2. LED_BLINKING 状态下，根据 phase 和 tick 差值判断切换时机
 * 3. phase=0: LED 已亮，等待 LED_BLINK_PERIOD_ON 后熄灭，phase->1
 * 4. phase=1: LED 已灭，等待 LED_BLINK_PERIOD_OFF 后点亮，剩余次数减一
 * 5. 剩余次数为 0 时，回到 LED_OFF
 */
void LED_Blink_Process(void) {
    if (led_state != LED_BLINKING) {
        return;
    }
    
    uint32_t now = GetTick();
    
    if (led_blink_phase == 0) {
        /* 当前亮着，等待熄灭时间 */
        if ((now - led_blink_tick) >= LED_BLINK_PERIOD_ON) {
            LED_Off();  // 熄灭，注意：LED_Off() 会把 led_state 改成 LED_OFF
            led_state = LED_BLINKING;  // 恢复为闪烁状态
            led_blink_phase = 1;
            led_blink_tick = now;
        }
    } else {
        /* 当前灭着，等待点亮时间 */
        if ((now - led_blink_tick) >= LED_BLINK_PERIOD_OFF) {
            led_blink_remaining--;  // 完成一次闪烁（亮+灭）
            
            if (led_blink_remaining == 0) {
                led_state = LED_OFF;  // 闪烁结束
                return;
            }
            
            LED_On();  // 继续下一次，LED_On() 会把 led_state 改成 LED_ON
            led_state = LED_BLINKING;
            led_blink_phase = 0;
            led_blink_tick = now;
        }
    }
}