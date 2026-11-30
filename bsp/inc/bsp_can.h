/*!
 * @file    bsp_can.h
 * @brief   CAN 板级支持包头文件
 * @details 提供 CAN0/CAN1 的初始化、动态波特率配置、收发接口及环形缓冲区读取接口。
 *
 * @author  胡泽斐
 * @version V0.1.0
 * @date    2026-11-29
 */

#ifndef BSP_CAN_H
#define BSP_CAN_H

#include <stdint.h>
#include "gd32c11x.h"   /* 引入底层外设定义 */

/* CAN 波特率及模式枚举 */
typedef enum {
    CAN_MODE_125K = 0,      /* 经典 CAN 125kbps */
    CAN_MODE_250K,          /* 经典 CAN 250kbps */
    CAN_MODE_500K,          /* 经典 CAN 500kbps */
    CAN_MODE_1000K,         /* 经典 CAN 1000kbps */
    CAN_MODE_FD_1000K_5000K,/* CAN FD: 仲裁段 1000kbps, 数据段 5000kbps */
    CAN_MODE_TEST_LOOPBACK  /* 回环测试模式 (1000k) */
} can_mode_t;

/* CAN 帧结构体 (兼容经典 CAN 和 CAN FD) */
typedef struct {
    uint32_t id;            /* CAN ID (标准帧为 11 位，扩展帧为 29 位) */
    uint8_t  is_ext;        /* 0: 标准帧, 1: 扩展帧 */
    uint8_t  is_remote;     /* 0: 数据帧, 1: 远程帧 */
    uint8_t  is_fd;         /* 0: 经典 CAN, 1: CAN FD */
    uint8_t  dlc;           /* 数据长度 (0~8 或 0~64) */
    uint8_t  data[64];      /* 数据载荷 (最大 64 字节) */
} can_frame_t;

/*!
 * @brief      初始化 CAN 硬件及引脚
 * @details    配置 GPIO 为复用功能，配置引脚重映射，并使能中断及环形缓冲区
 * @param[in]  none
 * @return     无
 */
void bsp_can_gpio_init(void);

/*!
 * @brief      配置 CAN 的波特率与模式
 * @details    根据传入的模式，计算位时序并配置控制器。可用于运行时动态切换。
 * @param[in]  can_periph: CAN0 或 CAN1
 * @param[in]  mode: 波特率及模式枚举
 * @return     无
 */
void bsp_can_config(uint32_t can_periph, can_mode_t mode);

/*!
 * @brief      发送 CAN 帧
 * @param[in]  can_periph: CAN0 或 CAN1
 * @param[in]  frame: 待发送的帧结构体指针
 * @return     0: 成功放入发送邮箱, -1: 失败 (无空闲邮箱)
 */
int8_t bsp_can_send(uint32_t can_periph, can_frame_t *frame);

/*!
 * @brief      从环形缓冲区中读取一帧 CAN 数据
 * @details    由主循环调用，非阻塞读取
 * @param[in]  can_periph: CAN0 或 CAN1
 * @param[out] frame: 用于保存读取数据的结构体指针
 * @return     0: 成功取出数据, -1: 队列为空
 */
int8_t bsp_can_get_rx_frame(uint32_t can_periph, can_frame_t *frame);

/*!
 * @brief      CAN0 接收中断处理函数（底层 ISR 调用）
 */
void bsp_can0_rx_irq_handler(void);

/*!
 * @brief      CAN1 接收中断处理函数（底层 ISR 调用）
 */
void bsp_can1_rx_irq_handler(void);

#endif /* BSP_CAN_H */