# BrakeSync — W1 基础运行环境

唯一固件分支 `firmware`。目标 YTM32B1LE05 / Cortex-M0+；参考 Keil MDK 5.43、Arm Compiler 6.24、DFP 1.4.0。

## 使用

1. 拉取 `firmware` 或下载源码 ZIP，解压至工程目录。
2. 打开 `target/keil/BrakeSync.uvprojx`（Target：YTM32B1LE05）。需要已安装的合法 Keil AC6 和器件包。
3. 执行 Rebuild all target files，保存日志、AXF/HEX/MAP。本轮负责人直接要求由本人在隔离制动功率的 YTM32B1LE0 EVB Q64 Rev.A 上烧录并观察 LED；禁止连接实际制动执行硬件。

官方固件 SDK 资源 V1.5.0 已直接纳入 `vendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/`，不再需要单独执行 SDK 导入脚本。原始 SDK 中两个超过本次接口单文件传输限制的大文件（SVD 调试描述、CMSIS DSP 公共查找表）以无损 `.xz` 保存；当前工程不使用这两项，拉取即可进行 W1 编译。以后需要时可运行 `python target/keil/restore_optional_sdk.py` 恢复原始文件并校验 SHA-256。许可、版本、排除项及哈希见 `docs/sdk-distribution.md`、`docs/sdk-manifest.json`。配置工具、Demo 及带保密限制的 Green Hills 链接文件不纳入公开仓库；不影响当前 Keil 工程引用。原始完整 SDK 由负责人本地保存。

Keil 分组：Application、Board、Startup、CMSIS、Device、Drivers（原厂）、Driver（自研）、Service。SDK 与启动/scatter 未修改。默认工程只保留正式基础模块与直接使用驱动的 main。新增 Board/Clock/Reset/GPIO/Interrupt/Timer/Timebase/OSIF，pTMR0 通道0 为统一1ms时间基准，不再使用临时 SysTick。看门狗仍暂关闭，仅限隔离功率的 EVB 验证，非产品策略。

## W1 实测：分步隔离故障

用户实板反馈 e270ed2 仅绿灯常亮：Clock_Init、Gpio_Init 已通过并成功点亮 GPIO，故障范围缩小至 Timer_Init 或其后的红灯写入。检查 SDK 1.5.0 LE0 特性头文件 pTMR_CLOCK_NAMES={SLOW_BUS_CLK}、IPC_pTMR0_INDEX=55，以及 CLOCK_DRV_GetFreq 中不区分外设是否具备功能时钟的说明，发现之前将 pTMR0_CLK 的 IPC 源频率非零作为门控成功判据不正确。本轮改用 SDK IPC_SetClockMode / IPC_GetClockMode，仅开启并回读 pTMR 门控，计数频率查询 SLOW_BUS_CLK；保持 GPIO 及系统时钟配置、main、Timer 和中断逻辑不变。实际 SRCSEL 回读值和停驻点尚未获取，故根因仍需烧录确认。

接通 J14，复位后连续运行。绿色低有效，先独立点亮，不等待定时器。

| LED | 预期 | 诊断含义 |
|---|---|---|
| LED5 绿 | 常亮 | Clock_Init、Gpio_Init 返回成功，LED 写入有效 |
| LED4 蓝 | 每 500 ms 翻转 | CH1 周期中断及回调实际运行，不依赖 CH0 |
| LED6 红 | Timer_Init 后点亮，进入循环每 250 ms 翻转 | pTMR 初始化返回后点亮；持续闪烁说明 CH0 Timebase 和 OSIF 延时推进 |

全灭优先查 Clock_Init / Gpio_Init 或启动；绿亮红灭优先查 Timer_Init；绿红常亮蓝不闪，检查 CH1 配置、启动、pTMR IRQ 及 CH0 初始化；蓝闪红常亮重点查 CH0/OSIF。灯仅提供定位线索，失败停驻位置和寄存器才是根因证据。

本轮 main 暂不调用 Board_Init，避免其合并初始化掩盖故障阶段；GPIO IRQ 未配置、按键不参与测试。CH0 与 CH1 同源时钟，不证明绝对精度。CH2/3 暂不启用。正常目标仍是通过正式驱动验证，不允许连接制动功率。真实 Keil、烧录和实板待重新验证。

已从当前源码树删除旧 src/validation 联合验证、专项自动测试、其专属 Host 测试，以及仅供旧测试使用的 BoardInfo、EvbLed 和 Board_LedsReady。历史源码可由 Git 提交 8ba3b8b 恢复。独立的 tests/timebase_osif_test.c 仍保留，用于正式时间服务和 OSIF 的 Host 回归，不参与 Keil 固件编译。历史说明见 [W1 驱动专项实板验证](docs/w1-driver-validation.md)、[W1 基础运行环境](docs/w1-foundation.md)、[代码质量整改](docs/w1-code-quality-review.md)。旧 Watch 字段、红灯故障指示和按键切换行为不适用当前 main。完整 SDK 集成、真实 AC6 编译及实板结果须重新记录，历史 PASS 不继承。未实施正式调度、看门狗、通信、BMA510 或制动控制。

[固件工程认知基线](docs/firmware-engineering-baseline.md)：当前基础驱动验证优先采用直接 API 调用、可观察现象和单步跟踪；正式驱动与测试框架分开，不因简化示例而删除正式驱动契约或异常检查。

## 开发规范

自研 C/H 遵循 [C 语言编码规范](docs/c-coding-standard.md)、[嵌入式模块设计规范](docs/embedded-module-design.md) 与 [固件本地 Skill](skills/firmware-c-development/SKILL.md)。提交前运行 `python tools/check_c_style.py` 并逐文件审查。原版 SDK 不进行格式化。
