/*!
 * @file    bsp_usb.c
 * @brief   USB 板级支持包源文件
 * @details 配置 USB 引脚 (PA11/PA12)、时钟和中断。
 *
 * @author  胡泽斐
 * @version V0.1.0
 * @date    2026-11-28
 */

#include "gd32c11x.h"
#include "bsp_usb.h"

/*!
 * @brief      初始化 USB 硬件（引脚、时钟、中断）
 * @param[in]  none
 * @param[out] none
 * @return     无
 */
void bsp_usb_init(void)
{
    /* 1. 使能 GPIOA 和 USBFS 时钟 */
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_USBFS);
    
    /* 2. 配置 PA11 (USB_DM) 和 PA12 (USB_DP) 为复用推挽输出 */
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_11 | GPIO_PIN_12);

    /* 3. 配置 USB 中断 */
    /* 注意：中断名必须和启动文件 startup_gd32c11x.s 中的一致，你的是 USBFS_IRQn */
    nvic_irq_enable(USBFS_IRQn, 1, 0);
}

/*!
 * @brief      USB 微秒级延时
 * @details    基于 120MHz 主频的粗略软件延时
 * @param[in]  usec: 需要延时的微秒数
 * @return     无
 */
void usb_udelay(const uint32_t usec)
{
    uint32_t count = 0;
    const uint32_t utime = (120 * usec / 7);
    do {
        if (++count > utime) {
            return;
        }
    } while (1);
}

/*!
 * @brief      USB 毫秒级延时
 * @param[in]  msec: 需要延时的毫秒数
 * @return     无
 */
void usb_mdelay(const uint32_t msec)
{
    usb_udelay(msec * 1000);
}
