/*!
 * @file    bsp_led.h
 * @brief   LED 板级支持包头文件
 * @details 声明红灯（PA10）、绿灯 1（PA9）、绿灯 2（PA8）的初始化与控制接口。
 *
 * @author  胡泽斐
 * @version V0.1.0
 * @date    2026-11-24
 */

#ifndef BSP_LED_H
#define BSP_LED_H

#include <stdint.h>

/* LED 语义编号，从 0 开始，与内部引脚数组下标一致 		*/
#define BSP_LED_RED         0U      /* 红灯，PA10 		*/
#define BSP_LED_GREEN1      1U      /* 绿灯 1，PA9 	*/
#define BSP_LED_GREEN2      2U      /* 绿灯 2，PA8 	*/
#define BSP_LED_COUNT       3U      /* LED 总数 		*/

/*!
 * @brief      初始化 LED 所用 GPIO
 * @details    使能 GPIOA 时钟，将 PA8、PA9、PA10 配置为推挽输出，
 *             并将所有 LED 置为关闭状态。
 * @param[in]  none
 * @param[out] none
 * @return     无
 */
void bsp_led_init(void);

/*!
 * @brief      点亮指定 LED
 * @param[in]  led LED 语义编号，取值为 BSP_LED_RED、
 *                 BSP_LED_GREEN1 或 BSP_LED_GREEN2
 * @param[out] none
 * @return     无
 * @note       编号越界时不执行任何操作。
 */
void bsp_led_on(uint8_t led);

/*!
 * @brief      熄灭指定 LED
 * @param[in]  led LED 语义编号，取值为 BSP_LED_RED、
 *                 BSP_LED_GREEN1 或 BSP_LED_GREEN2
 * @param[out] none
 * @return     无
 * @note       编号越界时不执行任何操作。
 */
void bsp_led_off(uint8_t led);

/*!
 * @brief      翻转指定 LED 状态
 * @param[in]  led LED 语义编号，取值为 BSP_LED_RED、
 *                 BSP_LED_GREEN1 或 BSP_LED_GREEN2
 * @param[out] none
 * @return     无
 * @note       编号越界时不执行任何操作。
 */
void bsp_led_toggle(uint8_t led);

/*!
 * @brief      点亮所有 LED
 * @param[in]  none
 * @param[out] none
 * @return     无
 */
void bsp_led_all_on(void);

/*!
 * @brief      熄灭所有 LED
 * @param[in]  none
 * @param[out] none
 * @return     无
 */
void bsp_led_all_off(void);

#endif /* BSP_LED_H */
