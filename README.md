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

## W1 实测：正式 UART 驱动

用户已确认三路 GPIO 输出及 CH1 周期中断功能正常；ecf16da 串口助手收到正确启动字符串，UART1 TX 正常功能通过，RX 未验证。用户反馈独立复位问题已解决，具体硬件处理未记录。CH0、Timebase、OSIF 仍待实板验证。

本轮新增 src/bsw/driver/uart/uart.c/.h，Board_UartConfig 持有 UART1、PTC9/8 ALT2、115200 8N1；Clock_EnablePeripheral 增加 UART0/1/2 的 FIRC 功能时钟。main 仅调用自研驱动，不直接使用原厂 UART SDK 或引脚寄存器。支持实例独立初始化、7/8 数据位、1/2 停止位、无/奇/偶校验、9600～1000000 baud，当前仅 UART1 115200 8N1 具备前版 TX 实测依据。其余配置须验证。

UART_DRV_Init 复用 SDK 初始化；发现 SDK 1.5.0 UART_DRV_RxIrqHandler 按初始 FIFO 字数循环，接收缓冲区完成后没有退出循环，短缓冲区可能越界。因此暂不启用 UART IRQ 或 DMA，采用 SDK 硬件访问函数实现非阻塞字节收发，RX FIFO 仅初始化一次，区分无数据/参数错误/溢出/帧/噪声/校验错误。当前驱动只由主循环单一调用方使用；不提供环形缓冲、持续高速接收或产品级超时监督。调用方可在 BUSY 时返回并按自己的时间策略决定重试。SDK 初始化可能无限等待；main 的发送等待仅为 EVB 示例，不作为产品阻塞策略。中断收发、批量传输与完整异常恢复仍待设计验证。

操作：仅连接隔离功率的 EVB，Type-C 数据线连接电脑，串口 115200 8N1 无流控，关闭本地回显和自动追加换行。按 SW3，预期收到 BrakeSync UART1 Ready! 和 UART TX OK；手动发送 A、B、C，逐个原样回显，蓝灯每字节翻转，绿灯常亮，红灯表示接收错误或初始化失败。上次 TX 实测不能继承为新封装的实测 PASS。

Keil 仅新增 uart.c/.h 文件引用和对应 IncludePath；保留已确认的 UseTargetDll=1、bUseTDR=1、全部烧录/调试设置、SDK 编译选择及其他工程参数。原厂 SDK 未修改，正式控制逻辑未启用。实际 Keil 编译及新封装实板待验证。

已从当前源码树删除旧 src/validation 联合验证、专项自动测试、其专属 Host 测试，以及仅供旧测试使用的 BoardInfo、EvbLed 和 Board_LedsReady。历史源码可由 Git 提交 8ba3b8b 恢复。独立的 tests/timebase_osif_test.c 仍保留，用于正式时间服务和 OSIF 的 Host 回归，不参与 Keil 固件编译。历史说明见 [W1 驱动专项实板验证](docs/w1-driver-validation.md)、[W1 基础运行环境](docs/w1-foundation.md)、[代码质量整改](docs/w1-code-quality-review.md)。旧 Watch 字段、红灯故障指示和按键切换行为不适用当前 main。完整 SDK 集成、真实 AC6 编译及实板结果须重新记录，历史 PASS 不继承。未实施正式调度、看门狗、通信协议、BMA510 或制动控制。

[固件工程认知基线](docs/firmware-engineering-baseline.md)：当前基础驱动验证优先采用直接 API 调用、可观察现象和单步跟踪；正式驱动与测试框架分开，不因简化示例而删除正式驱动契约或异常检查。

## 开发规范

自研 C/H 遵循 [C 语言编码规范](docs/c-coding-standard.md)、[嵌入式模块设计规范](docs/embedded-module-design.md) 与 [固件本地 Skill](skills/firmware-c-development/SKILL.md)。提交前运行 `python tools/check_c_style.py` 并逐文件审查。原版 SDK 不进行格式化。
