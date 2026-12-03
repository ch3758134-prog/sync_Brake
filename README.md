# BrakeSync — W1 基础运行环境

唯一固件分支 `firmware`。目标 YTM32B1LE05 / Cortex-M0+；参考 Keil MDK 5.43、Arm Compiler 6.24、DFP 1.4.0。

## 使用

1. 拉取 `firmware` 或下载源码 ZIP，解压至工程目录。
2. 打开 `target/keil/BrakeSync.uvprojx`（Target：YTM32B1LE05）。需要已安装的合法 Keil AC6 和器件包。
3. 执行 Rebuild all target files，保存日志、AXF/HEX/MAP。本轮负责人直接要求由本人在隔离制动功率的 YTM32B1LE0 EVB Q64 Rev.A 上烧录并观察 LED；禁止连接实际制动执行硬件。

官方固件 SDK 资源 V1.5.0 已直接纳入 `vendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/`，不再需要单独执行 SDK 导入脚本。原始 SDK 中两个超过本次接口单文件传输限制的大文件（SVD 调试描述、CMSIS DSP 公共查找表）以无损 `.xz` 保存；当前工程不使用这两项，拉取即可进行 W1 编译。以后需要时可运行 `python target/keil/restore_optional_sdk.py` 恢复原始文件并校验 SHA-256。许可、版本、排除项及哈希见 `docs/sdk-distribution.md`、`docs/sdk-manifest.json`。配置工具、Demo 及带保密限制的 Green Hills 链接文件不纳入公开仓库；不影响当前 Keil 工程引用。原始完整 SDK 由负责人本地保存。

Keil 分组：Application、Board、Startup、CMSIS、Device、Drivers（原厂）、Driver（自研）、Service。SDK 与启动/scatter 未修改。默认工程只保留正式基础模块与直接使用驱动的 main。新增 Board/Clock/Reset/GPIO/Interrupt/Timer/Timebase/OSIF，pTMR0 通道0 为统一1ms时间基准，不再使用临时 SysTick。看门狗仍暂关闭，仅限隔离功率的 EVB 验证，非产品策略。

## W1 实测：直接使用驱动

当前默认工程直接执行 src/main.c，不启动自动测试框架。接通 J14 LED 和 J13 按键跳线，复位后正常现象如下：

| LED | 使用接口 | 预期现象 |
|---|---|---|
| LED4 蓝 | Timer_Configure / Timer_Start / Gpio_Toggle | CH1 每 500 ms 中断翻转一次，完整周期约 1 s |
| LED5 绿 | Timebase_NowMs / Timebase_Elapsed | 主循环每约 1000 ms 翻转一次，完整周期约 2 s |
| LED6 红 | OSIF_TimeDelay / Gpio_Toggle | 主循环每约 250 ms 翻转一次，完整周期约 0.5 s |

红灯在本版是正常验证输出，不是故障灯。SW1 按下时 Board 的 GPIO IRQ 更新 key1_edges，可通过 Keil Watch 或 GPIO_IRQHandler 断点观察；没有消抖，不等于按键次数，不再控制闪烁速度。SW2 在本示例未使用。CH0 保留给 Timebase；CH2/3 不启用。三种计时均依赖同源时钟，需独立仪器测量实际精度；绿灯受主循环 250 ms 轮询影响。仅验证正常调用，不覆盖信号量、NVIC 异常路径及全部 Timer 通道。

已从当前源码树删除旧 src/validation 联合验证、专项自动测试、其专属 Host 测试，以及仅供旧测试使用的 BoardInfo、EvbLed 和 Board_LedsReady。历史源码可由 Git 提交 8ba3b8b 恢复。独立的 tests/timebase_osif_test.c 仍保留，用于正式时间服务和 OSIF 的 Host 回归，不参与 Keil 固件编译。历史说明见 [W1 驱动专项实板验证](docs/w1-driver-validation.md)、[W1 基础运行环境](docs/w1-foundation.md)、[代码质量整改](docs/w1-code-quality-review.md)。旧 Watch 字段、红灯故障指示和按键切换行为不适用当前 main。完整 SDK 集成、真实 AC6 编译及实板结果须重新记录，历史 PASS 不继承。未实施正式调度、看门狗、通信、BMA510 或制动控制。

[固件工程认知基线](docs/firmware-engineering-baseline.md)：当前基础驱动验证优先采用直接 API 调用、可观察现象和单步跟踪；正式驱动与测试框架分开，不因简化示例而删除正式驱动契约或异常检查。

## 开发规范

自研 C/H 遵循 [C 语言编码规范](docs/c-coding-standard.md)、[嵌入式模块设计规范](docs/embedded-module-design.md) 与 [固件本地 Skill](skills/firmware-c-development/SKILL.md)。提交前运行 `python tools/check_c_style.py` 并逐文件审查。原版 SDK 不进行格式化。
