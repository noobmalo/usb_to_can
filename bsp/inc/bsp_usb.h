/*!
 * @file    bsp_usb.h
 * @brief   USB 板级支持包头文件
 * @details 声明 USB 引脚初始化及中断配置接口。
 *
 * @author  胡泽斐
 * @version V0.1.0
 * @date    2026-11-28
 */

#ifndef BSP_USB_H
#define BSP_USB_H

/*!
 * @brief      初始化 USB 硬件（引脚、时钟、中断）
 * @param[in]  none
 * @param[out] none
 * @return     无
 */
void bsp_usb_init(void);

#endif /* BSP_USB_H */