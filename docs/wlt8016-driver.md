# WLT8016 蓝牙设备驱动

## 设计依据及限制

本轮可访问的资料为厂商公开 WLT8016 BLE Module Specification V1.2（修订记录 2020-04-07），FCC ID 2AOO6-WLT8016，https://fccid.io/2AOO6-WLT8016/User-Manual/User-manual-4754263.pdf ，以及 BrakeSync 总体设计 D2.2 中 U7 VCC3V3、BT_RX/BT_TX 的硬件语义。此前用户提供的 F1_15 Rev2.1 原件未检索到，不能确认与公开 V1.2 的版本差异。公开手册 §1.1、§3.3、§4.1、§6 确认串口透传、可选 RTS/CTS 和 AT 命令模式，具体 AT 命令依赖另行提供的软件应用文档。公开参考图的模块 PA6/17=BT_RX，PA7/16=BT_TX；模块实际固件及产品接线必须核实。不得照搬旧板的 USART0 编号为云途 UART0。

本轮实现已经配置为 UART 透传模式的模块字节流接口；没有依据确定默认波特率、串口格式、上电等待、模式切换、连接事件、AT 命令、GATT UUID、BLE MTU、配对、密钥或固件版本。上述参数均未冻结。模块供电、IO 电平匹配、接线及实际固件能力由 BoardCfg/集成与供应商资料确认，当前 EVB 不新增虚构的蓝牙引脚，也不占用现有板载 USB UART1。

## 模块边界与接口

src/bsw/device/wlt8016/wlt8016.c/.h 只依赖现有 UART 和 Interrupt 接口，不使用云途 SDK。Board 先初始化独占 UART（与实际模块匹配的 8 位数据格式，且两端配置为无硬件流控），确认模块供电稳定、透传模式正确，再调用 Wlt8016_Init(instance) 绑定。仅检查 MCU UART 空闲；不是模块硬件初始化、探测或 BLE 连接检查。成功绑定一次后由设备模块独占，其他模块不得读写同一 UART。启动失败可显式重试绑定，不重复初始化 MCU UART。模块状态由唯一主循环调用方持有，不支持 ISR 调用。

Write/Read 每次最多处理 64 字节，作为软件轮询预算，不代表模块 BLE 包长或 MTU。没有内部等待和队列，不保留调用者缓冲。OK 表示请求长度完成；BUSY 可能有部分进度，计数表示有效前缀；发送只续传未写入的后缀。Read 只修改有效前缀；UART 溢出、帧、噪声、校验错误原样返回，应用协议层丢弃未完成报文并重新同步。UART invalid 不得作为正常断开处理。TxStatus 只表示 MCU 串口移位器和发送通路完成，不能代表 BLE 链路发出或手机收到。无连接状态推断；上层不得将收到的任意字节作为制动授权。

当前 UART 使用 FIFO 轮询，没有中断环形缓冲、DMA 或硬件流控。若任务阻塞（尤其 I2C 等待），UART 可能溢出；不能承诺连续透传不丢数据或实时性。后续按实际数据量和最坏服务间隔设计并实测 UART 缓冲/流控能力，再实施产品通信层。产品协议、帧界定、CRC、序号、数据时效、认证、命令许可和断链处理不属于本设备驱动；无线通信异常不得影响基础制动的独立运行。未实现 AT/连接管理，不把透传源码称为完整 BLE 协议驱动。

## 验证

当前 main 仍为 Timebase/OSIF 验证，不启动蓝牙、传感器、看门狗或制动功率。首次实测前先确认模块准确型号、固件/AT 应用手册及实际串口参数，确认 VCC、GND、TX/RX 交叉连接和电平，使用独立 EVB 验证。验证手机与 MCU 双向透传、部分发送及续传、RX 无数据、连续数据溢出、UART 接收错误、断开重连、异常报文。链路连接和远端接收须由独立证据确认。未经实际编译和实板验证，不作产品释放。

Keil 仅在现有 Device Driver 组加入两个文件及一个包含路径。保留原 SDK、Debug、Utilities、Flash Algorithm 和 main。

## 本轮软件验证证据

- 将候选提交的 wlt8016.c/.h 复制至临时工作目录，git hash-object 分别匹配 dbb92b2ae5318fa7533e33953a0ddd90f931b54d、a7bc996f8b4d1f63009cbe22b49cabc241d69d91。
- 根据现有 uart.h、interrupt.h 的实际接口建立精简声明及临时 UART mock。GCC C11 -Wall -Wextra -Werror -fsanitize=undefined 独立编译并执行 assert 通过：未绑定、非法实例、忙时绑定、重复绑定、调用上下文、空指针、长度边界、部分发送与续传、二进制字节、无数据、部分读取及溢出、64 字节边界、TX 状态。临时 mock 未入库，不作为完整可重复测试基线。
- Clang --target=arm-none-eabi -mcpu=cortex-m0plus -mthumb -std=c11 -ffreestanding -Wall -Wextra -Werror 在相同精简接口声明下独立编译通过。不是完整固件或 SDK 构建。
- 新增 C/H 机械排版规则检查通过，完整仓库 Python 风格脚本未运行。当前环境直接 Git 拉取失败（DNS），真实 Keil 编译/链接及模块/手机实测未进行。
