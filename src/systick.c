/*!
 * @file    systick.c
 * @brief   SysTick 定时器配置文件
 * @details 提供 SysTick 初始化、毫秒级延时和延时计数递减接口。
 *
 * @author  胡泽斐
 * @version V0.1.0
 * @date    2026-11-24
 */

/*
    Copyright (c) 2026, GigaDevice Semiconductor Inc.

    Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

    1. Redistributions of source code must retain the above copyright notice, this
       list of conditions and the following disclaimer.
    2. Redistributions in binary form must reproduce the above copyright notice,
       this list of conditions and the following disclaimer in the documentation
       and/or other materials provided with the distribution.
    3. Neither the name of the copyright holder nor the names of its contributors
       may be used to endorse or promote products derived from this software without
       specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
OF SUCH DAMAGE.
*/

#include "gd32c11x.h"
#include "systick.h"

/*!
 * @brief 毫秒延时计数器
 * @details 由 delay_1ms() 设置初值，由 SysTick 中断中的 delay_decrement() 递减。
 */
static volatile uint32_t delay;

/*!
 * @brief      配置 SysTick 定时器
 * @details    将 SysTick 配置为 1 kHz 中断，即每 1 ms 触发一次中断；
 *             同时设置 SysTick 中断优先级。
 * @param[in]  none
 * @param[out] none
 * @return     无
 */
void systick_config(void)
{
    /* 配置 SysTick 定时器产生 1 kHz 中断，即每 1 ms 触发一次中断 */
    if (SysTick_Config(SystemCoreClock / 1000U)) {
        /* 配置失败，进入死循环 */
        while (1) {
        }
    }

    /* 配置 SysTick 中断优先级 */
    NVIC_SetPriority(SysTick_IRQn, 0x00U);
}

/*!
 * @brief      毫秒级延时
 * @details    设置延时计数初值后，等待 SysTick 中断将计数递减至 0。
 * @param[in]  count 延时时间，单位为毫秒
 * @param[out] none
 * @return     无
 */
void delay_1ms(uint32_t count)
{
    /* 设置延时计数初值 */
    delay = count;

    /* 等待 SysTick 中断将延时计数递减至 0 */
    while (0U != delay) {
    }
}

/*!
 * @brief      递减延时计数
 * @details    由 SysTick 中断周期调用；若延时计数不为 0，则递减 1。
 * @param[in]  none
 * @param[out] none
 * @return     无
 */
void delay_decrement(void)
{
    /* 若延时计数不为 0，则递减 1 */
    if (0U != delay) {
        delay--;
    }
}
