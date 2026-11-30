/*!
 * @file    bsp_can.c
 * @brief   CAN 板级支持包源文件
 * @details 实现 CAN0/CAN1 的初始化、动态波特率及 FD 收发，并包含软件环形缓冲区。
 *
 * @author  胡泽斐
 * @version V0.1.0
 * @date    2026-11-29
 */

#include "gd32c11x.h"
#include "bsp_can.h"

/* =========================================================================
 * 1. 软件环形缓冲区 (Ring Buffer) 定义
 * ========================================================================= */

/* 定义缓冲区大小，必须是 2 的幂次方，方便用位运算取模 */
#define CAN_RX_BUF_SIZE  64
#define CAN_RX_BUF_MASK  (CAN_RX_BUF_SIZE - 1)

typedef struct {
    can_frame_t buffer[CAN_RX_BUF_SIZE];
    volatile uint16_t head; /* 写入位置（中断里写） */
    volatile uint16_t tail; /* 读取位置（主循环里读） */
} can_ring_buffer_t;

/* 为 CAN0 和 CAN1 各定义一个独立的缓冲区 */
static can_ring_buffer_t can0_rx_buf;
static can_ring_buffer_t can1_rx_buf;

/* 向队列中存入一帧数据 */
static void can_rx_buffer_push(can_ring_buffer_t *rb, can_receive_message_struct *rx_msg)
{
    uint16_t next_head = (rb->head + 1) & CAN_RX_BUF_MASK;
    
    /* 如果队列满了，丢弃当前数据（避免覆盖老数据引发错乱） */
    if (next_head != rb->tail) {
        can_frame_t *frame = &rb->buffer[rb->head];
        
        /* 解析 CAN ID */
        if (rx_msg->rx_ff == CAN_FF_EXTENDED) {
            frame->id = rx_msg->rx_efid;
            frame->is_ext = 1;
        } else {
            frame->id = rx_msg->rx_sfid;
            frame->is_ext = 0;
        }
        
        frame->is_remote = (rx_msg->rx_ft == CAN_FT_REMOTE) ? 1 : 0;
        frame->is_fd = (rx_msg->fd_flag == CAN_FDF_FDFRAME) ? 1 : 0;
        frame->dlc = rx_msg->rx_dlen;
        
        /* 拷贝数据 */
        for (uint8_t i = 0; i < frame->dlc && i < 64; i++) {
            frame->data[i] = rx_msg->rx_data[i];
        }
        
        /* 更新头指针 */
        rb->head = next_head;
    }
}

/* =========================================================================
 * 2. 提供给业务层调用的出队接口
 * ========================================================================= */

/*!
 * @brief      从队列中取出一帧 CAN 数据
 * @param[in]  can_periph: CAN0 或 CAN1
 * @param[out] frame: 用于接收数据的结构体指针
 * @return     0: 成功取出数据, -1: 队列为空
 */
int8_t bsp_can_get_rx_frame(uint32_t can_periph, can_frame_t *frame)
{
    can_ring_buffer_t *rb = (can_periph == CAN0) ? &can0_rx_buf : &can1_rx_buf;
    
    /* 头尾指针相等表示队列为空 */
    if (rb->head == rb->tail) {
        return -1; 
    }
    
    /* 取出数据并更新尾指针 */
    *frame = rb->buffer[rb->tail];
    rb->tail = (rb->tail + 1) & CAN_RX_BUF_MASK;
    
    return 0; 
}

/* =========================================================================
 * 3. BSP 初始化与收发配置
 * ========================================================================= */

/*!
 * @brief      初始化 CAN 硬件及引脚
 * @details    配置 PB8/PB9 (CAN0) 和 PB5/PB6 (CAN1)，并开启重映射
 * @param[in]  none
 * @return     无
 */
void bsp_can_gpio_init(void)
{
    /* 1. 使能 GPIOB 和 AFIO（复用功能）时钟 */
    rcu_periph_clock_enable(RCU_GPIOB);
    rcu_periph_clock_enable(RCU_AF);  

    /* 2. ★ 核心步骤：配置 CAN 引脚重映射 ★ */
    gpio_pin_remap_config(GPIO_CAN0_PARTIAL_REMAP, ENABLE);
    gpio_pin_remap_config(GPIO_CAN1_REMAP, ENABLE);

    /* 3. 配置 CAN0 引脚 (PB9=TXD, PB8=RXD) */
    gpio_init(GPIOB, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_9);
    gpio_init(GPIOB, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, GPIO_PIN_8);

    /* 4. 配置 CAN1 引脚 (PB6=TXD, PB5=RXD) */
    gpio_init(GPIOB, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_6);
    gpio_init(GPIOB, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, GPIO_PIN_5);

    /* 5. 使能 CAN0 和 CAN1 外设时钟 */
    rcu_periph_clock_enable(RCU_CAN0);
    rcu_periph_clock_enable(RCU_CAN1);

    /* 6. 初始化环形缓冲区 */
    can0_rx_buf.head = 0;
    can0_rx_buf.tail = 0;
    can1_rx_buf.head = 0;
    can1_rx_buf.tail = 0;

    /* 7. 配置中断优先级 */
    nvic_irq_enable(CAN0_RX0_IRQn, 2, 0);
    nvic_irq_enable(CAN1_RX0_IRQn, 2, 0);
}

/*!
 * @brief      配置 CAN 的波特率与模式
 * @details    进入初始化模式配置，完成后退出。可动态调用。
 * @param[in]  can_periph: CAN0 或 CAN1
 * @param[in]  mode: 波特率枚举
 * @return     无
 */
void bsp_can_config(uint32_t can_periph, can_mode_t mode)
{
    can_parameter_struct can_init_para;
    can_fdframe_struct   can_fd_para;
    can_fd_tdc_struct    tdc_para;

    can_deinit(can_periph);
    
    /* 延时等待 CAN 外设复位释放后稳定 */
    for(volatile int i=0; i<10000; i++); 

    can_struct_para_init(CAN_INIT_STRUCT, &can_init_para);

    can_init_para.working_mode = CAN_NORMAL_MODE;
    can_init_para.resync_jump_width = CAN_BT_SJW_1TQ;
    can_init_para.time_segment_1 = CAN_BT_BS1_15TQ; 
    can_init_para.time_segment_2 = CAN_BT_BS2_4TQ;
    
    /* 根据模式配置波特率 (基于 CANCLK = 60MHz) */
    switch (mode) {
        case CAN_MODE_125K:
            can_init_para.prescaler = 24; 
            can_init(can_periph, &can_init_para);
            break;
        case CAN_MODE_250K:
            can_init_para.prescaler = 12; 
            can_init(can_periph, &can_init_para);
            break;
        case CAN_MODE_500K:
            can_init_para.prescaler = 6;  
            can_init(can_periph, &can_init_para);
            break;
        case CAN_MODE_1000K:
            can_init_para.prescaler = 3;  
            can_init(can_periph, &can_init_para);
            break;
            
        case CAN_MODE_FD_1000K_5000K:
            can_init_para.prescaler = 3;
            can_init(can_periph, &can_init_para); 
            
            can_struct_para_init(CAN_FD_FRAME_STRUCT, &can_fd_para);
            can_fd_para.fd_frame = ENABLE;                    
            can_fd_para.excp_event_detect = DISABLE;          
            can_fd_para.delay_compensation = ENABLE;          
            
            can_fd_para.data_prescaler = 1;
            can_fd_para.data_time_segment_1 = CAN_DBT_DBS1_8TQ; 
            can_fd_para.data_time_segment_2 = CAN_DBT_DBS2_3TQ; 
            can_fd_para.data_resync_jump_width = CAN_DBT_SWJ_1TQ;
            can_fd_para.iso_bosch = CAN_FDMOD_ISO;            
            
            tdc_para.tdc_mode = CAN_TDCMOD_CALC_AND_OFFSET;   
            tdc_para.tdc_filter = 0;                          
            tdc_para.tdc_offset = 10;                         
            can_fd_para.p_delay_compensation = &tdc_para;
            
            can_fd_init(can_periph, &can_fd_para);
            break;
						
        case CAN_MODE_TEST_LOOPBACK:
            can_init_para.prescaler = 3;
            can_init_para.working_mode = CAN_LOOPBACK_MODE; 
            can_init(can_periph, &can_init_para);
            break;   
				
        default:
            can_init_para.prescaler = 3;
            can_init(can_periph, &can_init_para);
            break;
    }

    /* 4. 配置过滤器，接收所有帧 */
    can_filter_mask_mode_init(0x00000000, 0x00000000, CAN_STANDARD_FIFO0, 0);

    /* 5. 使能接收中断 */
    can_interrupt_enable(can_periph, CAN_INTEN_RFNEIE0);
}

/*!
 * @brief      发送 CAN 帧
 * @param[in]  can_periph: CAN0 或 CAN1
 * @param[in]  frame: 待发送的帧结构体指针
 * @return     0: 成功放入发送邮箱, -1: 失败
 */
int8_t bsp_can_send(uint32_t can_periph, can_frame_t *frame)
{
    can_transmit_message_struct tx_msg;
    
    /* 检查是否有空闲的发送邮箱 */
    if (CAN_TRANSMIT_NOMAILBOX == can_transmit_states(can_periph, CAN_MAILBOX0) &&
        CAN_TRANSMIT_NOMAILBOX == can_transmit_states(can_periph, CAN_MAILBOX1) &&
        CAN_TRANSMIT_NOMAILBOX == can_transmit_states(can_periph, CAN_MAILBOX2)) {
        return -1; 
    }
    
    can_struct_para_init(CAN_TX_MESSAGE_STRUCT, &tx_msg);
    
    if (frame->is_ext) {
        tx_msg.tx_efid = frame->id;
        tx_msg.tx_ff = CAN_FF_EXTENDED;
    } else {
        tx_msg.tx_sfid = frame->id;
        tx_msg.tx_ff = CAN_FF_STANDARD;
    }
    
    tx_msg.tx_ft = frame->is_remote ? CAN_FT_REMOTE : CAN_FT_DATA;
    tx_msg.tx_dlen = frame->dlc;
    
    for (uint8_t i = 0; i < frame->dlc && i < 64; i++) {
        tx_msg.tx_data[i] = frame->data[i];
    }

    if (frame->is_fd) {
        tx_msg.fd_flag = CAN_FDF_FDFRAME;       
        tx_msg.fd_brs = CAN_BRS_ENABLE;         
        tx_msg.fd_esi = CAN_ESI_DOMINANT;       
    } else {
        tx_msg.fd_flag = CAN_FDF_CLASSIC;       
        tx_msg.fd_brs = CAN_BRS_DISABLE;
    }

    can_message_transmit(can_periph, &tx_msg);
    
    return 0;
}

/* =========================================================================
 * 4. 中断处理函数 (生产者)
 * ========================================================================= */

/*!
 * @brief      CAN0 接收中断处理函数
 */
void bsp_can0_rx_irq_handler(void)
{
    can_receive_message_struct rx_msg;
    if (can_interrupt_flag_get(CAN0, CAN_INT_FLAG_RFL0) == SET) {
        can_message_receive(CAN0, CAN_FIFO0, &rx_msg);
        /* ★ 核心变更：将数据推入环形缓冲区 */
        can_rx_buffer_push(&can0_rx_buf, &rx_msg);
    }
}

/*!
 * @brief      CAN1 接收中断处理函数
 */
void bsp_can1_rx_irq_handler(void)
{
    can_receive_message_struct rx_msg;
    if (can_interrupt_flag_get(CAN1, CAN_INT_FLAG_RFL0) == SET) {
        can_message_receive(CAN1, CAN_FIFO0, &rx_msg);
        /* ★ 核心变更：将数据推入环形缓冲区 */
        can_rx_buffer_push(&can1_rx_buf, &rx_msg);
    }
}