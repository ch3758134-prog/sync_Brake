# BrakeSync — YTM32B1LE05 Keil 工程（简洁开发板基线）

本目录是**完整的 Keil MDK 工程**，不是单独的驱动补丁。基于 `sync_Brake/firmware` 的已存在代码和云途 SDK，以新的简洁目录组织，原有厂商文件的 Git Blob SHA 未改变。

## 打开、编译和下载

1. 在 Windows 解压整个 ZIP，**不要只复制 Project 文件夹**。
2. 双击 `Project/BrakeSync.uvprojx`，使用 Keil MDK μVision。
3. 目标 MCU `YTM32B1LE05`，项目引用 DFP `YTMicro.YTM32B1LE0_DFP.1.4.0` 和 Arm Compiler 6。
4. 执行 **Project > Rebuild all target files**，观察 Keil `Build Output`，确保 0 errors，排查所有警告。
5. 连接开发板调试器，先确认 **Options for Target > Debug / Utilities / Flash Download** 与开发板、实际 Pack 和探针匹配，再 **Flash > Download**。
6. Keil 应在 `Project/Objects/` 输出 `BrakeSync.axf` 和 `BrakeSync.hex`（具体文件以本机实际编译结果为准）。

**验证状态：Keil 项目引用静态验证由 GitHub Actions 执行；此处尚无 Windows Keil/ArmClang 编译结果、无烧录与开发板测试。**

## 目录与测试模式

```text
BrakeSync/
├── Project/           Keil 工程、Objects、Listings
├── App/               简洁 main.c
├── Driver/            GPIO、Clock、UART1、BMA510、WLT8016、时基
├── Board/             本开发板 GPIO 映射、时钟与 PinMux 入口
├── Test/              GPIO、时间基准、UART1 测试，以及离线 BMA510 测试
└── Vendor/
    ├── Config/        YCT 原始配置和 .yct 文件
    ├── Startup/       原始启动、向量、链接脚本
    └── SDK/           云途 SDK + CMSIS + OSIF + 许可证
```

在 `Test/test_config.h` 修改唯一一行 `BRAKESYNC_TEST_MODE`：
- `BRAKESYNC_TEST_GPIO`（默认）：PTD7 LED 500ms 翻转；PTE0/PTE1 按键上升沿 IRQ 触发 PTD6 LED 翻转；Keil Watch 观察 `g_brakesync_test_status`。
- `BRAKESYNC_TEST_TIMEBASE`：检测软件 1s 周期，使用 `test_timebase_get_stats()` 查看累计统计。
- `BRAKESYNC_TEST_UART1`：UART1 使用 PTC8 RX / PTC9 TX，YCT 115200 8N1；接收数据后 Watch 查看 `g_uart1_received_bytes` 和 `g_uart1_last_byte`，驱动底层支持异步 TX，测试不会自动给蓝牙模块发送未知控制字节。

不要给一个小外设创建独立的 Keil 工程；这里所有模式使用**同一个** `.uvprojx`。各测试实现均在 Test 文件中，main 不塞外设测试代码。

## 设备驱动边界

- `Driver/bma510_device.c/h` 已提供基于 Bosch BMA510 手册的寄存器操作与数据转换；当前云途 SDK 子集**不含可直接集成的 I2C 主机驱动**，没有真实 MCU 总线适配，因此**BMA510 未能实板读取**，也不能选作当前目标测试。
- `Driver/wlt8016_transport.c/h` 只是 UART 字节流封装；**不代表 WLT8016 蓝牙连接、AT 指令或手机 GATT 协议已验证**。
- `Vendor/Config/dma_config.c` 仍有 `DMA_REQ_DISABLED`，UART1 采用中断方式，**不能称 DMA 完成**。
- 软件默认 LED/按键配置仅适用于当前云途 EVB，不对应最终产品板。

## 安全与事实边界

**EVB_NO_BRAKE_POWER**：这是 MCU 外设测试工程，没有任何实际制动功率输出实现；不得直接烧录为实际房车制动控制器。需要先确认实物引脚、有效电平、故障关闭链路以及制动硬件设计。

## Git 管理

这是独立的 `firmware-keil-simple` 分支，旧 `firmware` 分支保持不变，便于对比/恢复。此分支主要目标是实板快速验证，历史复杂 ASW/BSW 占位文件没有迁入；不是产品全部算法的功能发布版。
