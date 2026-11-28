/*!
 * @file    usbd_winusb.h
 * @brief   WinUSB 自定义设备类头文件
 * @details 声明自定义类回调结构体及对外接口。
 *
 * @author  胡泽斐
 * @version V0.1.0
 * @date    2026-11-28
 */

#ifndef USBD_WINUSB_H
#define USBD_WINUSB_H

/* 
 * 只包含底层 USB 核心定义。
 * usb_ch9_std.h 提供了 usb_desc_dev, usb_desc_ep 等标准结构体。
 * usbd_enum.h 提供了 usb_dev, usb_req 等类型。
 */
#include "usbd_enum.h"
#include "usb_ch9_std.h"    
#include "usbd_conf.h"

/* 解决某些库版本没有暴露字符串索引宏的问题 */
#ifndef STR_IDX_LANGID
#define STR_IDX_LANGID              0U
#define STR_IDX_MFC                 1U
#define STR_IDX_PRODUCT             2U
#define STR_IDX_SERIAL              3U
#endif

#ifndef ENG_LANGID
#define ENG_LANGID                  0x0409U /* 英语 (美国) */
#endif

/* 自定义类不需要底层默认命令，定义一个无效命令即可 */
#define NO_CMD                      0xFFU

/* 定义收发缓冲区大小 */
#define WINUSB_DATA_MAX_SIZE        64U

/*!
 * @brief WinUSB 设备的数据处理结构体
 * @details 用于在 USB 中断和主循环之间传递数据与状态
 */
typedef struct {
    uint8_t data[WINUSB_DATA_MAX_SIZE]; /*!< 数据收发缓冲区 */
    uint32_t receive_length;            /*!< 接收到的数据长度 */
    uint8_t packet_receive;             /*!< 数据接收完成标志位 */
    uint8_t packet_sent;                /*!< 数据发送完成标志位 */
} usb_winusb_handler;

/* 导出描述符和类结构体供 main.c 调用 */
extern usb_desc winusb_desc;
extern usb_class_core winusb_class;

/*!
 * @brief      通过 USB IN 端点发送数据
 * @param[in]  udev: USB 设备句柄
 * @param[in]  buf: 待发送数据缓冲区指针
 * @param[in]  len: 待发送数据长度
 * @return     无
 */
void winusb_data_send(usb_dev *udev, uint8_t *buf, uint32_t len);

/*!
 * @brief      启动 USB OUT 端点接收
 * @details    调用此函数后，USB 硬件才会开始接收 PC 发来的数据
 * @param[in]  udev: USB 设备句柄
 * @return     无
 */
void winusb_data_receive(usb_dev *udev);

#endif /* USBD_WINUSB_H */