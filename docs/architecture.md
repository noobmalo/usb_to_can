# 软件架构设计

本文档描述 **USB to CAN（USB_TO_CAN_V1.0）** 项目的软件架构、分层原则、
模块职责及核心数据流向。编码时应严格遵循此架构，确保模块解耦与可维护性。

> 约定：本文档描述“系统是如何组织的”，具体接口实现见代码，硬件约束见 `hardware-notes.md`。

## 1. 架构概述

本项目采用**分层架构（Layered Architecture）**。从底层到顶层依次为：
硬件 → 官方固件库 → 板级支持包（BSP） → 中间件（Middleware） → 应用层（App）。
外加贯穿全局的**系统级模块**（时基、中断入口、主循环调度）。

核心设计原则：
1. **单向依赖**：上层可以调用下层，下层绝不调用上层。
2. **职责隔离**：BSP 不包含业务逻辑；App 不直接操作寄存器。
3. **官方库只读**：`firmware/` 目录下的代码不修改，所有适配在 BSP 层完成。

## 2. 目录与架构映射

```text
usb_to_can/
├── main.c                # 系统级：程序入口与调度
├── systick.c             # 系统级：毫秒时基
├── gd32c11x_it.c         # 系统级：中断服务入口（ISR 薄壳）
│
├── app/                  # 应用层：业务逻辑
│   ├── app_main.c        # 业务总入口（app_init/app_poll）
│   ├── app_usb_can.c     # USB↔CAN 双向转发核心逻辑
│   └── app_led.c         # LED 状态机控制
│
├── middleware/           # 中间件层：协议与通用封装
│   ├── usb_cdc/          # USB CDC 虚拟串口封装
│   └── can_protocol/     # USB 帧格式解析、CAN 帧打包/解包
│
├── bsp/                  # 板级支持包：芯片外设初始化
│   ├── bsp_clock.c       # 时钟树配置 (120MHz)
│   ├── bsp_gpio.c        # 基础 GPIO 配置
│   ├── bsp_can.c         # CAN0 / CAN1 初始化与收发
│   ├── bsp_usb.c         # USB 引脚与时钟配置
│   └── bsp_led.c         # LED 引脚控制（纯硬件层）
│
└── firmware/             # 官方固件库与 CMSIS（只读）
```

## 3. 各层职责说明

### 3.1 系统级文件（根目录）
- **`main.c`**：仅负责初始化顺序调用（时钟、外设、系统）与主循环 `app_poll()` 的调度。不包含任何具体业务代码。
- **`systick.c`**：提供 `delay_1ms()` 阻塞延时，以及供系统运行节拍使用的计数。
- **`gd32c11x_it.c`**：所有中断服务函数（ISR）。**严格约定：ISR 内只做清标志和调用对应的 `xxx_irq_handler()`，具体处理下沉到 BSP 或 Middleware。**

### 3.2 BSP 层（Board Support Package）
- **职责**：把芯片外设初始化到“可用状态”，提供最基础的硬件读写接口。不包含任何协议逻辑。
- **`bsp_can.c`**：提供 `bsp_can_init()`、`bsp_can_send_frame()`、`bsp_can_rx_irq_handler()`。
- **`bsp_usb.c`**：配合官方 USB 库，提供 USB 硬件层初始化。
- **`bsp_led.c`**：提供 `bsp_led_on()`、`bsp_led_off()` 等纯硬件控制接口，不关心 LED 为什么闪烁。

### 3.3 中间件层（Middleware）
- **职责**：处理协议解析、数据缓冲、帧格式转换。
- **`can_protocol/`**：负责将 USB 收到的字节流按协议解析为“CAN 帧结构体”，或将“CAN 帧结构体”打包为 USB 字节流。不涉及底层硬件读写。
- **`usb_cdc/`**：基于官方 USB 库的 CDC 类封装，提供 `usb_cdc_send_data()` 接口，并处理接收回调。

### 3.4 应用层（App）
- **职责**：实现产品业务逻辑，即“USB 收数据发给 CAN，CAN 收数据发给 USB”。
- **`app_usb_can.c`**：核心桥梁。调用 `can_protocol` 解析数据，调用 `bsp_can_send_frame` 发送；反之亦然。
- **`app_led.c`**：业务级 LED 逻辑。例如：收到 CAN 报文时，点亮绿灯 100ms。调用 `bsp_led_*` 实现。

## 4. 核心数据流向

### 4.1 数据下行（PC → USB → CAN）
1. PC 通过 USB 发送数据。
2. USB 硬件触发中断，进入 `gd32c11x_it.c` 的 `USBD_xxx_IRQHandler`。
3. ISR 调用 USB 库回调，将数据存入接收缓冲区，并通知应用层（或置标志位）。
4. `app_usb_can.c` 在主循环中检测到新数据，调用 `can_protocol` 解析。
5. 解析成功后，调用 `bsp_can_send_frame()`。
6. 硬件将数据通过 CAN 总线发出，同时调用 `app_led` 更新指示灯状态。

### 4.2 数据上行（CAN → USB → PC）
1. 外部 CAN 报文到达，触发 CAN 接收中断。
2. `gd32c11x_it.c` 的 `CANx_RXx_IRQHandler` 调用 `bsp_can_rx_irq_handler()`。
3. BSP 层将收到的帧存入软件队列（或全局缓冲区），并置标志。
4. `app_usb_can.c` 在主循环中检测到标志，取出 CAN 帧。
5. 调用 `can_protocol` 将 CAN 帧打包为 USB 数据流格式。
6. 调用 `usb_cdc_send_data()` 将数据通过 USB 发送给 PC。
7. 同时调用 `app_led` 更新指示灯状态。

## 5. 关键设计约定

### 5.1 中断与主循环的协作
- **禁止在中断中执行耗时操作**（如直接调用 `usb_cdc_send_data` 阻塞发送）。
- **采用“生产者-消费者”模型**：中断（生产者）将数据放入环形缓冲区（Ring Buffer）并置标志；主循环（消费者）检测到标志后取出处理。

### 5.2 并发与缓冲区保护
- 若后续引入 RTOS，需在缓冲区读写处加入互斥锁或使用无锁队列。
- 在当前裸机（Bare-metal）架构下，注意在读写共享变量（如 `volatile` 标志位、环形缓冲区指针）时保证原子操作（如短暂关中断）。

### 5.3 调试信息输出
- 在 USB CDC 尚未跑通前，可通过 UART 输出调试日志。
- 注意：USB 和 CAN 调试时，避免将大量日志打印混入数据流中，以免干扰正常业务数据。

## 6. 后续扩展预留

- **双路 CAN 独立通道**：`bsp_can.c` 内部实现时，应将 CAN0 和 CAN1 的句柄分开（使用结构体或独立变量封装）。`app_usb_can.c` 在解析 USB 数据时，需预留 1 个字节标识目标通道（CAN0 或 CAN1）。
- **协议扩展**：后续若需支持 CAN FD，`can_protocol` 中需增加对数据长度 > 8 字节的打包与解包逻辑。

## 7. 变更记录

| 日期       | 变更说明                                                 |
| ---------- | -------------------------------------------------------- |
| 2026-11-24 | 初始版本，确定 BSP / Middleware / App 三层架构及数据流向 |