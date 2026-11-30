# 软件架构设计

本文档描述 **USB to CAN（USB_TO_CAN_V1.0）** 项目的软件架构、分层原则、
模块职责及核心数据流向。编码时应严格遵循此架构，确保模块解耦与可维护性。

> 约定：本文档描述“系统是如何组织的”，具体接口实现见代码，硬件约束见 `hardware-notes.md`。

## 1. 架构概述

本项目采用**分层架构（Layered Architecture）**。从底层到顶层依次为：
硬件 → 官方固件库 → 板级支持包（BSP） → 中间件（Middleware） → 应用层（App）。
外加贯穿全局的**系统级模块**（时基、中断入口、主循环调度）。

**核心设计原则**：
1. **单向依赖**：上层可以调用下层，下层绝不调用上层。
2. **职责隔离**：BSP 不包含业务逻辑；App 不直接操作寄存器。
3. **官方库只读**：`firmware/` 目录下的代码不修改，所有适配在 BSP 层和 Middleware 层完成。
4. **上位机兼容优先**：USB 通信采用 **WinUSB（厂商自定义 Bulk 传输）** 方案，严格匹配旧工程的 VID、PID 和端点配置。
5. **事件驱动调度**：彻底抛弃旧工程基于 TIM3 定时器中断轮询全系统的做法。全面采用“中断（生产者） + 主循环（消费者）”模型，保证系统在高并发下的实时响应能力。

## 2. 目录与架构映射

```text
usb_to_can/
├── src/
│   ├── main.c            # 系统级：程序入口与主循环调度
│   ├── systick.c         # 系统级：毫秒时基
│   └── gd32c11x_it.c     # 系统级：中断服务入口（ISR 薄壳）
│
├── app/                  # 应用层：业务逻辑
│   ├── app_usb_can.c     # USB↔CAN 双向转发及配置处理核心逻辑
│   └── app_led.c         # LED 状态机控制
│
├── middleware/           # 中间件层：协议与通用封装
│   ├── usb_drivers/      # USB 驱动 (底层核心库)
│   ├── usb_device/       # USB 设备 (底层枚举与标准请求)
│   ├── usb_class/        # USB 自定义类 (WinUSB 描述符与端点回调)
│   └── can_protocol/     # USB 帧格式解析、CAN 帧打包/解包、配置命令解析
│
├── bsp/                  # 板级支持包：芯片外设初始化
│   ├── bsp_clock.c       # 时钟树配置 (120MHz，CAN/USB 时钟树)
│   ├── bsp_can.c         # CAN0 / CAN1 初始化、位时序配置、收发及环形缓冲区
│   ├── bsp_usb.c         # USB 引脚 (PA11/PA12) 与 48MHz 时钟配置
│   └── bsp_led.c         # LED 引脚控制（纯硬件层）
│
└── firmware/             # 官方固件库与 CMSIS（只读）
```

## 3. 各层职责说明

### 3.1 系统级文件（src 目录）
- **`main.c`**：仅负责初始化顺序调用（时钟、外设、系统）与主循环 `app_usb_can_poll()` 的调度。不包含任何具体业务代码。
- **`systick.c`**：提供 `delay_1ms()` 阻塞延时，以及供系统运行节拍使用的计数。
- **`gd32c11x_it.c`**：所有中断服务函数（ISR）。**严格约定：ISR 内只做清标志和调用对应的 `xxx_irq_handler()`，具体处理下沉到 BSP 或 Middleware。** 目前包含 `SysTick_Handler`、`USBFS_IRQHandler` 和 `CANx_RXx_IRQHandler`。

### 3.2 BSP 层（Board Support Package）
- **职责**：把芯片外设初始化到“可用状态”，提供最基础的硬件读写接口。不包含任何协议逻辑。
- **`bsp_clock.c`**：将系统主频配置为 120MHz，APB1 降频至 60MHz 以满足 CAN 要求，并配置 USB 48MHz 时钟。
- **`bsp_can.c`**：提供经典 CAN 和 CAN FD 的位时序配置。
  - `bsp_can_gpio_init()`：配置 PB8/PB9, PB5/PB6 并开启引脚重映射。
  - `bsp_can_config()`：动态配置 CAN_BT 和 CAN_FDBT 寄存器，实现波特率切换。
  - `bsp_can_send()`：根据帧类型（经典/FD）封装数据并发送。
  - **环形缓冲区**：提供 `bsp_can_get_rx_frame()`。ISR 收到数据后存入软件队列，主循环通过此接口读取。
- **`bsp_usb.c`**：配合官方 USB 库，提供 USB 硬件层初始化（包括 PA11/PA12 引脚配置、USBFS 中断使能及软件延时函数）。
- **`bsp_led.c`**：提供 `bsp_led_on()`、`bsp_led_toggle()` 等纯硬件控制接口。

### 3.3 中间件层（Middleware）
- **职责**：处理协议解析、数据缓冲、帧格式转换以及 USB 设备类封装。
- **`usb_drivers/` & `usb_device/`**：官方 USB 底层库（Core 和 DCD），负责最底层的 USB 寄存器操作和协议栈。**只读不改**。
- **`usb_class/`**：WinUSB 自定义类封装。包含设备描述符、配置描述符、微软 OS 描述符（实现免驱识别），以及数据收发回调（`winusb_out` / `winusb_in`）。
- **`can_protocol/`**：负责解析 USB 收到的字节流，**严格遵循真实逆向协议**。
  - `proto_parse_downlink()`：解析小端格式的 CAN ID，提取通道和 `can_frame_t`。
  - `proto_pack_uplink()`：将 CAN 帧打包为固定 64 字节的 USB 协议流。
  - `proto_pack_status()`：生成 0xFF 心跳包/状态包。

### 3.4 应用层（App）
- **职责**：实现产品业务逻辑。
- **`app_usb_can.c`**：核心调度器，运行在主循环中。
  - 检测到 USB 收到数据（`winusb_out` 置位）后，调用 `can_protocol` 解析。
  - 若是 **发送数据命令（0x00）**，调用 `bsp_can_send()` 发送。
  - 若是 **设置波特率命令（0x06）**，调用 `bsp_can_config()` 动态切换。
  - 轮询 `bsp_can_get_rx_frame()` 检查 CAN 环形缓冲区，有数据则调用 `winusb_data_send()` 发回 PC。

## 4. 核心数据流向

### 4.1 数据下行（PC → USB → CAN）
1. PC 通过上位机发送 64 字节的 Bulk OUT 数据（端点 `0x01`）。
2. 触发 USB 硬件中断，`winusb_out` 回调将数据存入缓冲区，并置位接收标志。
3. `app_usb_can_poll()` 在主循环中检测到标志，清除标志并调用 `proto_parse_downlink()` 解析。
4. 若解析出是发送数据帧，提取出目标通道（CAN0/CAN1）和 `can_frame_t`，调用 `bsp_can_send()` 发出。
5. 若解析出是波特率修改命令，调用 `bsp_can_config()`，并回复状态包。

### 4.2 数据上行（CAN → USB → PC）
1. 外部 CAN 报文到达，触发 `CANx_RX0_IRQHandler` 中断。
2. 中断内调用 `bsp_can0_rx_irq_handler()`，将接收到的报文压入软件环形缓冲区（Ring Buffer）。
3. `app_usb_can_poll()` 在主循环中不断轮询调用 `bsp_can_get_rx_frame()`。
4. 取出数据后，调用 `proto_pack_uplink()` 打包为固定 64 字节。
5. 调用 `winusb_data_send()` 将数据发给 PC，同时翻转对应通道的通讯指示灯。

## 5. 关键设计约定

### 5.1 中断与主循环的协作
- **禁止在中断中执行耗时操作**（如直接调用 `winusb_data_send` 阻塞发送，或进行复杂的协议解析）。
- **采用“生产者-消费者”模型**：中断（生产者）将数据放入环形缓冲区（Ring Buffer）并置标志；主循环（消费者）检测到标志后取出处理。

### 5.2 并发与缓冲区保护
- 若后续引入 RTOS，需在缓冲区读写处加入互斥锁或使用无锁队列。
- 在当前裸机（Bare-metal）架构下，注意在读写共享变量（如 `volatile` 标志位、环形缓冲区指针）时保证原子操作（如短暂关中断）。

### 5.3 动态切换波特率的风险控制
- 切换波特率（`bsp_can_config`）会导致 CAN 控制器进入初始化模式，总线上正在发送的数据会丢失。
- 架构要求：切换动作必须由上层（App 层）收到明确的配置指令后触发，且执行期间应关闭 CAN 接收中断，避免产生错误帧。

### 5.4 抛弃全局定时器轮询，全面采用事件驱动
- **旧方案（已废弃）**：公司旧工程将 USB 收发、CAN 收发、LED 闪烁全部塞进 `TIM3_IRQHandler` 中轮询。这种方案耦合度极高，且在高并发下会阻塞定时器，导致系统失去响应。
- **新方案（当前）**：采用 **“中断（生产者）+ 主循环（消费者）”** 架构。
  - USB 和 CAN 的中断仅负责将数据压入环形缓冲区（Ring Buffer）。
  - 应用层 `app_usb_can.c` 在 `main.c` 的 `while(1)` 中通过 `app_poll()` 轮询检查缓冲区，进行协议解析和转发。
  - 超时检测（如旧代码中的心跳包）通过 `SysTick` 记录时间戳在主循环中进行软件判断，彻底解放中断资源。

## 6. 后续扩展预留

- **双路 CAN 独立通道**：`bsp_can.c` 内部实现时，应将 CAN0 和 CAN1 的句柄分开。`app_usb_can.c` 在解析 USB 数据时，需预留 1 个字节标识目标通道（CAN0 或 CAN1）。
- **性能优化（高负载）**：当前 USB 全速（FS）理论带宽约 1MB/s，对于 CAN FD 5Mbps 的满载流量（约 0.33MB/s），若频繁处理可能导致丢包。后续可通过**USB 端点双缓冲**和**更大的环形缓冲区**来优化吞吐量，或考虑在协议层将多个 CAN 帧打包在一个 USB 传输中。

## 7. 变更记录

| 日期       | 变更说明                                                     |
| ---------- | ------------------------------------------------------------ |
| 2026-11-24 | 初始版本，确定 BSP / Middleware / App 三层架构及数据流向     |
| 2026-11-28 | 更新 USB 通信方案为 WinUSB，完成底层类驱动封装及端点对接     |
| 2026-11-29 | 架构扩展，支持 TJA1042 硬件升级、CAN FD 通信及动态波特率切换机制 |
| 2026-11-30 | 废弃旧工程 TIM3 定时器轮询架构，改为事件驱动（主循环轮询+中断缓冲）；根据真实逆向协议更新数据流描述。 |