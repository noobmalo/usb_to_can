/*!
 * @file    main.c
 * @brief   主程序入口
 * @details 负责系统时基与外设的初始化，并维护应用层的主循环调度。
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

#include "main.h"
#include "systick.h"
#include "bsp_clock.h"
#include "bsp_led.h"

/*!
 * @brief      程序入口
 * @details    完成基础外设初始化后，进入死循环。后续的具体业务逻辑
 *             将统一收拢到 app_poll() 中调用。
 * @param[in]  none
 * @param[out] none
 * @return     不返回
 */
int main(void)
{
    /* 1. 初始化系统时钟到 120MHz */
    bsp_clock_init();

    /* 2. 系统时基初始化 (此时配置的 SysTick 会自动使用 120MHz 进行计算) */
    systick_config();

    /* 3. LED 初始化 */
    bsp_led_init();

    /* 主循环 */
    while (1) {
        /* 待 app 层建立后，这里将调用 app_poll() 进行业务轮询 */
    }
}
