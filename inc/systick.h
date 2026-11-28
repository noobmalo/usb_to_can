/*!
 * @file    systick.h
 * @brief   SysTick 定时器头文件
 * @details 声明 SysTick 初始化、毫秒级延时及延时计数递减接口。
 *
 * @author  胡泽斐
 * @version V0.1.0
 * @date    2026-11-24
 */

#ifndef SYSTICK_H
#define SYSTICK_H

#include <stdint.h>

/*!
 * @brief      配置 SysTick 定时器
 * @details    将 SysTick 配置为 1 kHz 中断，即每 1 ms 触发一次中断；
 *             同时设置 SysTick 中断优先级。
 * @param[in]  none
 * @param[out] none
 * @return     无
 */
void systick_config(void);

/*!
 * @brief      毫秒级延时
 * @details    设置延时计数初值后，等待 SysTick 中断将计数递减至 0。
 * @param[in]  count 延时时间，单位为毫秒
 * @param[out] none
 * @return     无
 */
void delay_1ms(uint32_t count);

/*!
 * @brief      递减延时计数
 * @details    由 SysTick 中断周期调用；若延时计数不为 0，则递减 1。
 * @param[in]  none
 * @param[out] none
 * @return     无
 */
void delay_decrement(void);

#endif /* SYSTICK_H */