/*!
 * @file    gd32c11x_it.c
 * @brief   中断服务函数入口文件
 * @details 提供系统异常与中断的服务函数。严格约定：ISR 只做薄壳，
 *          实际处理下沉到对应的 BSP 或 Middleware 层处理函数中。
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

#include "gd32c11x_it.h"
#include "systick.h"
#include "usbd_core.h"
#include "drv_usbd_int.h"
#include "bsp_can.h"

/*!
 * @brief      全局 USB 设备句柄 (定义在 main.c)
 * @details    供 USBFS 中断服务函数使用
 */
extern usb_core_driver usb_device;

/*!
 * @brief      处理不可屏蔽中断 (NMI) 异常
 * @details    若发生 NMI 异常，进入死循环等待复位。
 * @param[in]  none
 * @param[out] none
 * @return     无
 */
void NMI_Handler(void)
{
    while (1) {
    }
}

/*!
 * @brief      处理硬件错误 (HardFault) 异常
 * @details    若发生硬件错误，进入死循环。调试时可在此处打断点排查。
 * @param[in]  none
 * @param[out] none
 * @return     无
 */
void HardFault_Handler(void)
{
    while (1) {
    }
}

/*!
 * @brief      处理存储器管理错误 (MemManage) 异常
 * @details    若发生存储器管理错误，进入死循环。
 * @param[in]  none
 * @param[out] none
 * @return     无
 */
void MemManage_Handler(void)
{
    while (1) {
    }
}

/*!
 * @brief      处理总线错误 (BusFault) 异常
 * @details    若发生总线错误，进入死循环。
 * @param[in]  none
 * @param[out] none
 * @return     无
 */
void BusFault_Handler(void)
{
    while (1) {
    }
}

/*!
 * @brief      处理用法错误 (UsageFault) 异常
 * @details    若发生用法错误，进入死循环。
 * @param[in]  none
 * @param[out] none
 * @return     无
 */
void UsageFault_Handler(void)
{
    while (1) {
    }
}

/*!
 * @brief      处理系统服务调用 (SVC) 异常
 * @param[in]  none
 * @param[out] none
 * @return     无
 */
void SVC_Handler(void)
{
}

/*!
 * @brief      处理调试监控 (DebugMon) 异常
 * @param[in]  none
 * @param[out] none
 * @return     无
 */
void DebugMon_Handler(void)
{
}

/*!
 * @brief      处理 PendSV 异常
 * @details    通常用于 RTOS 的上下文切换，当前裸机环境下为空。
 * @param[in]  none
 * @param[out] none
 * @return     无
 */
void PendSV_Handler(void)
{
}

/*!
 * @brief      处理 SysTick 中断
 * @details    调用 systick 模块的递减函数，用于系统毫秒延时。
 * @param[in]  none
 * @param[out] none
 * @return     无
 */
void SysTick_Handler(void)
{
    delay_decrement();
}

/* =========================================================================
 * 外设中断服务函数
 * ========================================================================= */

/*!
 * @brief      CAN0 接收 FIFO0 中断服务函数
 * @details    薄壳，只调用 BSP 层的处理函数
 * @param[in]  none
 * @param[out] none
 * @return     无
 */
void CAN0_RX0_IRQHandler(void)
{
    bsp_can0_rx_irq_handler();
}

/*!
 * @brief      CAN1 接收 FIFO0 中断服务函数
 * @details    薄壳，只调用 BSP 层的处理函数
 * @param[in]  none
 * @param[out] none
 * @return     无
 */
void CAN1_RX0_IRQHandler(void)
{
    bsp_can1_rx_irq_handler();
}

/*!
 * @brief      USBFS 全局中断服务函数
 * @details    调用底层库的 USB 中断处理逻辑
 * @param[in]  none
 * @param[out] none
 * @return     无
 */
void USBFS_IRQHandler(void)
{
    usbd_isr(&usb_device);
}