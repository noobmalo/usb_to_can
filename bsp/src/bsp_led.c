/*!
 * @file    bsp_led.c
 * @brief   LED 板级支持包源文件
 * @details 实现红灯（PA10）、绿灯 1（PA9）、绿灯 2（PA8）的初始化与控制。
 *
 * @author  胡泽斐
 * @version V0.1.0
 * @date    2026-11-24
 */

#include "gd32c11x.h"
#include "bsp_led.h"

/*!
 * @brief 		LED 有效电平配置
 * @details 	1 表示高电平点亮，0 表示低电平点亮。
 *       			实际硬件低电平点亮   
 */
#define BSP_LED_ACTIVE_HIGH     0U

/* LED 端口与引脚映射，三个 LED 同在 GPIOA */
#define BSP_LED_PORT            GPIOA
#define BSP_LED_RCU_GPIO        RCU_GPIOA

/* 引脚与语义名的对应关系 */
#define BSP_LED_PIN_RED         GPIO_PIN_10     /* 红灯  ，PA10 */
#define BSP_LED_PIN_GREEN1      GPIO_PIN_9      /* 绿灯 1，PA9  */
#define BSP_LED_PIN_GREEN2      GPIO_PIN_8      /* 绿灯 2，PA8  */

#define BSP_LED_PINS_ALL        (BSP_LED_PIN_RED | BSP_LED_PIN_GREEN1 | BSP_LED_PIN_GREEN2)

/* LED 语义编号到引脚号的映射表，顺序必须与头文件中的编号一致 */
static const uint32_t s_led_pins[BSP_LED_COUNT] = {
    BSP_LED_PIN_RED,        /* BSP_LED_RED    -> PA10 */
    BSP_LED_PIN_GREEN1,     /* BSP_LED_GREEN1 -> PA9  */
    BSP_LED_PIN_GREEN2      /* BSP_LED_GREEN2 -> PA8  */
};

/*!
 * @brief      初始化 LED 所用 GPIO
 * @details    使能 GPIOA 时钟，将 PA8、PA9、PA10 配置为推挽输出，
 *             并将所有 LED 置为关闭状态。
 * @param[in]  none
 * @param[out] none
 * @return     无
 */
void bsp_led_init(void)
{
    /* 使能 GPIOA 时钟 */
    rcu_periph_clock_enable(BSP_LED_RCU_GPIO);

    /* 配置 PA8、PA9、PA10 为推挽输出，速度 50 MHz */
    gpio_init(BSP_LED_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, BSP_LED_PINS_ALL);

    /* 初始化后默认关闭所有 LED */
    bsp_led_all_off();
}

/*!
 * @brief      点亮指定 LED
 * @param[in]  led LED 语义编号，取值为 BSP_LED_RED、
 *                 BSP_LED_GREEN1 或 BSP_LED_GREEN2
 * @param[out] none
 * @return     无
 * @note       编号越界时不执行任何操作。
 */
void bsp_led_on(uint8_t led)
{
    if (led >= BSP_LED_COUNT) {
        return;
    }

#if BSP_LED_ACTIVE_HIGH
    gpio_bit_set(BSP_LED_PORT, s_led_pins[led]);
#else
    gpio_bit_reset(BSP_LED_PORT, s_led_pins[led]);
#endif
}

/*!
 * @brief      熄灭指定 LED
 * @param[in]  led LED 语义编号，取值为 BSP_LED_RED、
 *                 BSP_LED_GREEN1 或 BSP_LED_GREEN2
 * @param[out] none
 * @return     无
 * @note       编号越界时不执行任何操作。
 */
void bsp_led_off(uint8_t led)
{
    if (led >= BSP_LED_COUNT) {
        return;
    }

#if BSP_LED_ACTIVE_HIGH
    gpio_bit_reset(BSP_LED_PORT, s_led_pins[led]);
#else
    gpio_bit_set(BSP_LED_PORT, s_led_pins[led]);
#endif
}

/*!
 * @brief      翻转指定 LED 状态
 * @param[in]  led LED 语义编号，取值为 BSP_LED_RED、
 *                 BSP_LED_GREEN1 或 BSP_LED_GREEN2
 * @param[out] none
 * @return     无
 * @note       编号越界时不执行任何操作。
 */
void bsp_led_toggle(uint8_t led)
{
    if (led >= BSP_LED_COUNT) {
        return;
    }

    /* 读取当前输出电平并取反 */
    if (gpio_output_bit_get(BSP_LED_PORT, s_led_pins[led])) {
        gpio_bit_reset(BSP_LED_PORT, s_led_pins[led]);
    } else {
        gpio_bit_set(BSP_LED_PORT, s_led_pins[led]);
    }
}

/*!
 * @brief      点亮所有 LED
 * @param[in]  none
 * @param[out] none
 * @return     无
 */
void bsp_led_all_on(void)
{
#if BSP_LED_ACTIVE_HIGH
    gpio_bit_set(BSP_LED_PORT, BSP_LED_PINS_ALL);
#else
    gpio_bit_reset(BSP_LED_PORT, BSP_LED_PINS_ALL);
#endif
}

/*!
 * @brief      熄灭所有 LED
 * @param[in]  none
 * @param[out] none
 * @return     无
 */
void bsp_led_all_off(void)
{
#if BSP_LED_ACTIVE_HIGH
    gpio_bit_reset(BSP_LED_PORT, BSP_LED_PINS_ALL);
#else
    gpio_bit_set(BSP_LED_PORT, BSP_LED_PINS_ALL);
#endif
}
