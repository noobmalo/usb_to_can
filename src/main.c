/*!
 * @file    main.c
 * @brief   主程序入口
 * @details 完成系统、USB 初始化，并在主循环中处理 USB 接收。
 *
 * @author  胡泽斐
 * @version V0.1.0
 * @date    2026-11-28
 */

#include "main.h"
#include "systick.h"
#include "bsp_clock.h"
#include "bsp_led.h"
#include "bsp_usb.h"
#include "usbd_winusb.h"
#include "usbd_core.h"

/* 1. 必须定义为 usb_core_driver 类型 */
usb_core_driver usb_device;

int main(void)
{
    /* 1. 系统时钟初始化 (包含 48MHz USB 时钟) */
    bsp_clock_init();
    
    /* 2. 系统时基初始化 */
    systick_config();
    
    /* 3. LED 初始化 */
    bsp_led_init();

    /* 4. USB 硬件引脚及中断初始化 */
    bsp_usb_init();

    /* 5. 初始化 USB 设备（注意：库函数内部会自动调用 usbd_connect，千万不要再手动写） */
    usbd_init(&usb_device, &winusb_desc, &winusb_class);

    /* 6. 开启端点接收，准备接收 PC 发来的数据 */
    winusb_data_receive(&usb_device);

    /* 如果初始化没卡死，点亮红灯表示系统就绪 */
    bsp_led_on(BSP_LED_RED);

       while (1) {
        usb_winusb_handler *winusb = (usb_winusb_handler *)usb_device.dev.class_data[0];
        
        if ((winusb != NULL) && (winusb->packet_receive == 1U)) {
            winusb->packet_receive = 0; /* 清除标志位 */
            
            /* 翻转绿灯表示收到数据 */
            bsp_led_toggle(BSP_LED_GREEN1);
            
            /* 重新开启端点接收，准备接收下一包 */
            winusb_data_receive(&usb_device);
        }
    }
}