/*!
 * @file    main.c
 * @brief   主程序入口
 * @details 系统启动入口，负责基础外设初始化与主循环调度。
 *          业务逻辑统一由 app 层接管。
 *
 * @author  胡泽斐
 * @version V0.1.0
 * @date    2026-11-30
 */

#include "main.h"
#include "systick.h"
#include "bsp_clock.h"
#include "bsp_led.h"
#include "bsp_can.h"
#include "bsp_usb.h"
#include "usbd_winusb.h"
#include "usbd_core.h"

/* 必须保留此全局变量！gd32c11x_it.c 中的 USBFS_IRQHandler 引用了它 */
usb_core_driver usb_device;

/*!
 * @brief      主函数
 * @details    完成系统、USB、CAN 硬件初始化后进入主循环
 * @param[in]  none
 * @return     不返回
 */
int main(void)
{
    /* 1. 系统级初始化 */
    bsp_clock_init();       /* 配置 120MHz 主频 */
    systick_config();       /* 配置毫秒时基 */
    bsp_led_init();         /* 配置 LED 引脚 */

    /* 2. 外设初始化 */
    bsp_usb_init();         /* 配置 USB 引脚及中断 */
    bsp_can_gpio_init();    /* 配置 CAN 引脚、重映射及 AFIO 时钟 */

    /* 3. 启动 USB 设备栈 */
    usbd_init(&usb_device, &winusb_desc, &winusb_class);
    winusb_data_receive(&usb_device);

    /* 4. 状态指示：红灯常亮表示系统就绪 */
    bsp_led_on(BSP_LED_RED);

    /* 5. 主循环 */
    while (1) {
        /* 
         * TODO: 待 app 层开发完成后，此处将替换为 app_poll()。
         * 当前 app 层尚未建立，CAN 波特率模式也尚未从 USB 指令下发，
         * 因此暂不在此处调用 bsp_can_config 和 bsp_can_send。
         */
    }
}