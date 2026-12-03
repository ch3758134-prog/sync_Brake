# BrakeSync — W1 基础运行环境

唯一固件分支 `firmware`。目标 YTM32B1LE05 / Cortex-M0+；参考 Keil MDK 5.43、Arm Compiler 6.24、DFP 1.4.0。

## 使用

1. 拉取 `firmware` 或下载源码 ZIP，解压至工程目录。
2. 打开 `target/keil/BrakeSync.uvprojx`（Target：YTM32B1LE05）。需要已安装的合法 Keil AC6 和器件包。
3. 执行 Rebuild all target files，保存日志、AXF/HEX/MAP。本轮负责人直接要求由本人在隔离制动功率的 YTM32B1LE0 EVB Q64 Rev.A 上烧录并观察 LED；禁止连接实际制动执行硬件。

### 本地烧录配置

负责人已确认实板烧录需要 Utilities 中选择 Use Target Driver for Flash Programming 并勾选 Use Debug Driver。共享工程仅将 UseTargetDll 和 bUseTDR 设置为 1；保持手动下载、Debug 探针、Flash Algorithm 和其他本地配置不变。此配置经负责人手动验证，仓库修改后仍需实际下载确认。

使用同一个本地 Git 工作目录增量拉取，不要每次下载 ZIP 覆盖已有 Keil 工程。先关闭 Keil 或保存本机已验证的 Debug/Utilities/Flash Algorithm 配置；保留本机 `BrakeSync.uvprojx` 中的个人配置以及 `.uvoptx`，后者已被 Git 忽略。`git diff -- target/keil/BrakeSync.uvprojx` 可检查本地工程改动。若未来工程文件确有经批准的构建配置变更，先备份本机工程文件再合并必要的源码引用，保留烧录配置；不要强制 reset、checkout 或用仓库模板覆盖本机配置。仓库尚未获得负责人本机完整配置，不猜测调试器驱动或 Flash Algorithm。

官方固件 SDK 资源 V1.5.0 已直接纳入 `vendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/`，不再需要单独执行 SDK 导入脚本。原始 SDK 中两个超过本次接口单文件传输限制的大文件（SVD 调试描述、CMSIS DSP 公共查找表）以无损 `.xz` 保存；当前工程不使用这两项，拉取即可进行 W1 编译。以后需要时可运行 `python target/keil/restore_optional_sdk.py` 恢复原始文件并校验 SHA-256。许可、版本、排除项及哈希见 `docs/sdk-distribution.md`、`docs/sdk-manifest.json`。配置工具、Demo 及带保密限制的 Green Hills 链接文件不纳入公开仓库；不影响当前 Keil 工程引用。原始完整 SDK 由负责人本地保存。

Keil 分组：Application、Board、Startup、CMSIS、Device、Drivers（原厂）、Driver（自研）、Service。SDK 与启动/scatter 未修改。默认工程只保留正式基础模块与直接使用驱动的 main。新增 Board/Clock/Reset/GPIO/Interrupt/Timer/Timebase/OSIF，pTMR0 通道0 为统一1ms时间基准，不再使用临时 SysTick。看门狗仍暂关闭，仅限隔离功率的 EVB 验证，非产品策略。

## W1 实测：pTMR CH1 周期中断

用户反馈 e270ed2、137a6d8 仅绿灯常亮；57354a6 三个 LED 常亮，确认三路 GPIO 输出正常。588b9cd 烧录后红、蓝常亮且绿灯熄灭，说明 pTMR 时钟门控检查、NVIC 配置回读和 Timer_Init 已完成。以上为用户观察，不代表计数、中断及实际频率已验证；早期故障的确切根因尚未证实。

本轮保持上一版已通过的初始化顺序：Clock_Init、Gpio_Init、Clock_EnablePeripheral、Interrupt_Configure、Timer_Init。随后新增 Timer_Configure(CH1, 500000 us, TimerCallback) 和 Timer_Start(CH1)，主循环为空，蓝灯只由中断回调翻转。CH0、Timebase、OSIF、按键 IRQ 暂不启动。

| 蓝 LED4 | 绿 LED5 | 红 LED6 | 定位含义 |
|---|---|---|---|
| 灭 | 灭 | 灭 | 未到 GPIO 初始化成功后的点灯 |
| 灭 | 亮 | 灭 | pTMR 时钟使能或回读阶段未通过 |
| 亮 | 亮 | 灭（不闪） | 可能 NVIC 配置未通过，或 Timer_Start 已返回但尚无有效蓝灯翻转；需停驻点确认 |
| 亮 | 灭 | 亮 | CH1 配置未通过，或尚未执行后续点灯 |
| 亮 | 亮 | 亮 | Timer_Init 或 CH1 启动阶段未通过 |
| 灭或亮（不闪） | 亮 | 灭 | 若确认已到主循环，检查 pTMR 实际计数、IRQ、回调 |
| 每 500 ms 翻转 | 亮 | 灭 | CH1 周期中断及 GPIO 回调功能正常，标称完整周期 1 s |

正常预期为绿灯常亮、红灯熄灭、蓝灯约亮 0.5 s 灭 0.5 s。观察至少数秒；灯态仅提供线索，异常时需结合停驻位置。按配置慢速总线 12 MHz，CH1 重载值 5999999；实际频率须独立测量。此次只修改 main 和 README，正式驱动及 Keil 配置不动。真实编译及实板待验证，禁止连接制动功率。

实板结果更新：负责人反馈 0fa28fc 蓝灯正常闪烁，CH1 周期中断与 GPIO 回调的正常功能验证通过；未独立测量周期精度。CH0、Timebase、OSIF 尚未实板验证，暂转 UART1。

### 下一步 UART1 实板验证（待工程变更授权）

依据 RM-YTM32B1LE0-Q64-EVB-REVA V1.0 §4，板载 UART-USB 连接 UART1，TX=PTC9 ALT2（35 脚），RX=PTC8 ALT2（36 脚）。第一轮拟采用原厂 UART SDK，FIRC 功能时钟、115200 8N1、启动字符串及单字节回显；不启用 DMA 传输，不依赖尚未实测的 CH0/OSIF 延时。SDK 的轮询 API 不提供超时，限隔离功率的 EVB 验证，不作为正式业务阻塞策略。UART_DRV_Init 内仍创建 OSIF 信号量并安装 IRQ，需保留现有 OSIF 适配及 RAM 向量表机制。

当前 Keil 工程已引用但排除了 uart_driver.c、uart_hw_access.c、uart_irq.c、dma_driver.c、dma_hw_access.c、dma_irq.c。LE0 SDK 编译启用了 UART DMA 支持，UART 驱动内含 DMA 引用；拟仅启用上述六个已存在的编译单元，不初始化 DMA、不改变 Debug/Utilities/Flash Algorithm。待负责人授权后修改工程的 IncludeInBuild 及 UART 验证源码；目前保留已通过的 CH1 固件，不发布无法按默认工程构建的 UART 入口。

已从当前源码树删除旧 src/validation 联合验证、专项自动测试、其专属 Host 测试，以及仅供旧测试使用的 BoardInfo、EvbLed 和 Board_LedsReady。历史源码可由 Git 提交 8ba3b8b 恢复。独立的 tests/timebase_osif_test.c 仍保留，用于正式时间服务和 OSIF 的 Host 回归，不参与 Keil 固件编译。历史说明见 [W1 驱动专项实板验证](docs/w1-driver-validation.md)、[W1 基础运行环境](docs/w1-foundation.md)、[代码质量整改](docs/w1-code-quality-review.md)。旧 Watch 字段、红灯故障指示和按键切换行为不适用当前 main。完整 SDK 集成、真实 AC6 编译及实板结果须重新记录，历史 PASS 不继承。未实施正式调度、看门狗、通信、BMA510 或制动控制。

[固件工程认知基线](docs/firmware-engineering-baseline.md)：当前基础驱动验证优先采用直接 API 调用、可观察现象和单步跟踪；正式驱动与测试框架分开，不因简化示例而删除正式驱动契约或异常检查。

## 开发规范

自研 C/H 遵循 [C 语言编码规范](docs/c-coding-standard.md)、[嵌入式模块设计规范](docs/embedded-module-design.md) 与 [固件本地 Skill](skills/firmware-c-development/SKILL.md)。提交前运行 `python tools/check_c_style.py` 并逐文件审查。原版 SDK 不进行格式化。
