# BrakeSync — W1 基础运行环境

唯一固件分支 `firmware`。目标 YTM32B1LE05 / Cortex-M0+；参考 Keil MDK 5.43、Arm Compiler 6.24、DFP 1.4.0。

## Git 工作区

自研 C/H 使用 UTF-8 无 BOM、LF。仓库统一 Git 属性和编辑器设置，并对 Windows（autocrlf=true/false）及 Linux 检出进行 CI 验证。正常开发直接增量拉取；异常诊断与新工作区方法见 [跨平台 Git 检出规范](docs/git-workspace.md)。

## 主构建方式：VS Code + Arm GNU

新增 GCC/CMake/Ninja 构建入口，共用源码与 SDK，不依赖 Keil 链接器授权。根目录执行 `cmake --preset gcc-debug`、`cmake --build --preset gcc-debug`，或 VS Code Ctrl+Shift+B。输出 `build/gcc-debug/output/BrakeSync_Base.elf/.hex/.bin/.map`，须通过实际构建及镜像检查。详见 [VS Code GCC 构建手册](docs/gcc-vscode-build.md)。已新增 VS Code `BrakeSync: Build and Flash GCC Debug` 任务，按构建手册配置本地 OpenOCD 路径及可选 Ctrl+Alt+B。Keil 工程保持不变；在线调试单独验证。

## Keil 备用构建（历史及本地烧录设置）

1. 拉取 `firmware` 或下载源码 ZIP，解压至工程目录。
2. 打开 `target/keil/BrakeSync.uvprojx`（Target：YTM32B1LE05）。需要已安装的合法 Keil AC6 和器件包。
3. 执行 Rebuild all target files，保存日志、AXF/HEX/MAP。本轮负责人直接要求由本人在隔离制动功率的 YTM32B1LE0 EVB Q64 Rev.A 上烧录并观察 LED；禁止连接实际制动执行硬件。

### 本地烧录配置

负责人已确认实板烧录需要 Utilities 中选择 Use Target Driver for Flash Programming 并勾选 Use Debug Driver。共享工程仅将 UseTargetDll 和 bUseTDR 设置为 1；保持手动下载、Debug 探针、Flash Algorithm 和其他本地配置不变。此配置经负责人手动验证，仓库修改后仍需实际下载确认。

使用同一个本地 Git 工作目录增量拉取，不要每次下载 ZIP 覆盖已有 Keil 工程。先关闭 Keil 或保存本机已验证的 Debug/Utilities/Flash Algorithm 配置；保留本机 `BrakeSync.uvprojx` 中的个人配置以及 `.uvoptx`，后者已被 Git 忽略。`git diff -- target/keil/BrakeSync.uvprojx` 可检查本地工程改动。若未来工程文件确有经批准的构建配置变更，先备份本机工程文件再合并必要的源码引用，保留烧录配置；不要强制 reset、checkout 或用仓库模板覆盖本机配置。仓库尚未获得负责人本机完整配置，不猜测调试器驱动或 Flash Algorithm。

官方固件 SDK 资源 V1.5.0 已直接纳入 `vendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/`，不再需要单独执行 SDK 导入脚本。原始 SDK 中两个超过本次接口单文件传输限制的大文件（SVD 调试描述、CMSIS DSP 公共查找表）以无损 `.xz` 保存；当前工程不使用这两项，拉取即可进行 W1 编译。以后需要时可运行 `python target/keil/restore_optional_sdk.py` 恢复原始文件并校验 SHA-256。许可、版本、排除项及哈希见 `docs/sdk-distribution.md`、`docs/sdk-manifest.json`。配置工具、Demo 及带保密限制的 Green Hills 链接文件不纳入公开仓库；不影响当前 Keil 工程引用。原始完整 SDK 由负责人本地保存。

Keil 分组：Application、Board、Startup、CMSIS、Device、Drivers（原厂）、Driver（自研）、Device Driver（外部设备）、Service。SDK 与启动/scatter 未修改。默认工程只保留正式基础模块与直接使用驱动的 main。新增 Board/Clock/Reset/GPIO/Interrupt/Timer/Timebase/OSIF，pTMR0 通道0 为统一1ms时间基准，不再使用临时 SysTick。看门狗仍暂关闭，仅限隔离功率的 EVB 验证，非产品策略。

## W1 实测：Timebase 与 OSIF 延时（历史入口，非当前 main）

前期三路 GPIO 输出及 CH1 周期中断正常功能已获用户实板反馈；ecf16da 的原厂 UART TX 启动信息已收到。018ffd9 已建立正式 UART 驱动，用户回复 OK 后进入下一阶段，但没有独立的新封装 TX/RX 回显证据，故仍待补录。UART 正式源码、板级配置、工程引用保持原样；该历史版本 main 不启动 UART，串口无输出为预期。UART 验证方法保存在 018ffd9 的 README 和 main。

该历史验证版本 main 直接使用 Clock、GPIO、Timer、Timebase、OSIF：CH1 每 500 ms 中断翻转蓝灯，CH0 产生 1 ms tick，主循环每约 1000 ms 翻转绿灯，每次 OSIF_TimeDelay(250) 返回后翻转红灯。

| LED | 正常翻转间隔 | 完整亮灭周期 | 验证内容 |
|---|---|---|---|
| 蓝 LED4 | 500 ms | 1 s | CH1 独立中断回调 |
| 绿 LED5 | 约 1000 ms | 约 2 s | CH0、Timebase_NowMs / Elapsed |
| 红 LED6 | 约 250 ms | 约 0.5 s | OSIF_TimeDelay 正常返回 |

绿灯先点亮；初始化失败则红灯常亮并停驻。若蓝灯闪烁而红绿灯不变化，优先排查 CH0、Timebase 或 OSIF 等待路径。绿灯受 250 ms 主循环轮询粒度影响，三种时间均同源，不能据此证明绝对时钟精度。此次只验证时间服务和延时正常功能，信号量/超时/高负载及完整故障恢复仍待验证。不启用按键 IRQ、UART、DMA 或制动执行。正式驱动和 Keil 完全不变；实际编译及实板待执行。

下一阶段拟先封装并实测 I2C（优先使用 EVB 板载 EEPROM，不改 EEPROM 内容即可验证基本读通信），随后结合实际 BMA510 硬件连接与传感器资料完成总线及设备驱动；最终接口选择以实际硬件为准。新增源码时仅经授权修改必要 Keil 文件引用与包含路径，保持烧录配置。

### 新增正式 I2C 与 Watchdog 驱动（尚未实测）

I2C：src/bsw/driver/i2c/i2c.c/.h。使用 SDK 主机中断传输，支持 I2C0/1、7 位地址、100/400 kHz、写/读/写后重复 START 读；每方向最多 256 字节。调用方提供缓冲，整次事务使用 Timebase 期限，额外停滞循环上限仅作为软件保护，不是独立硬件超时。等待最终 STOP 和 BUSY 释放；错误返回后不继续使用部分读数据。已开始的事务失败时禁用对应 IRQ 并调用 SDK Deinit/IPC reset，解除 SDK 对调用方缓冲的引用，不自动恢复物理总线；确认总线恢复后显式重新初始化。SDK MasterAbortTransferData 不支持可靠接收取消，故不直接使用其阻塞等待或接收 abort。I2C 仅支持主循环单一调用方、单主机总线；当前不支持 DMA、从机、多主机重试或总线恢复。板级 EVB 配置 I2C0 PTD1/0 ALT5，100 kHz，J8 接板载 EEPROM；需确认外部上拉、供电及实际波形。I2C 功能时钟选择 FIRC/4 12 MHz，避免 SDK MasterInit 中 core/input 整数比为零。当前 main 不调用 I2C。

Watchdog：src/bsw/driver/watchdog/watchdog.c/.h。WDG0 选择 SDK WDG_SIRC_CLOCK，普通模式、超时直接复位、配置锁定至复位，支持启动、喂狗、计数读取。timeout_ticks 为硬件计数而非毫秒；计数源实际频率、复位时序、调试停机行为须实测后再定义产品超时值。SDK WDG_Config 解锁等待可能阻塞，且退出时无条件使能全局 IRQ，因此初始化只允许在未屏蔽中断的线程上下文。没有自动喂狗、周期 ISR 喂狗或运行期禁用接口；运行监督策略由后续 Service/ASW 决定。启动配置 DISABLE_WDOG 保持原样，当前 main 不启动 WDG。驱动启动失败不能推断硬件未启动。未定义产品的喂狗策略、复位后的制动安全策略及最终超时参数。

Keil 本轮只新增 4 个自研文件引用及 2 个包含路径，启用 SDK 的 i2c_driver.c、i2c_irq.c、wdg_driver.c、wdg_hw_access.c；之前已启用 DMA 依赖，不实际使用 DMA。Debug、Utilities、Flash Algorithm 等保持原样。新增模块仅为源码实现，尚未实际 Keil 编译、烧录和实板验证，不能用于实际制动输出。后续先验证时间服务、I2C EEPROM 读及看门狗，再依据 BMA510 和蓝牙模块规格建立设备层驱动；不在总线驱动内混入设备协议。

### BMA510 设备驱动

已增加 `src/bsw/device/bma510/bma510.c/.h`，基于现有 I2C 与 Timebase，完成协议选择、软复位、芯片识别、健康与配置检查及三轴原始采样。当前 main 不启用传感器；实际接线、I2C 实板及传感器采样尚待验证。详见 [BMA510 设备驱动设计及验证边界](docs/bma510-driver.md)。

### WLT8016 蓝牙设备驱动

新增 `src/bsw/device/wlt8016/wlt8016.c/.h`：基于已初始化的专用 UART，提供有界非阻塞透传读写及部分传输计数。模块默认通信参数、AT、连接管理待实际固件和应用手册确认；不启动蓝牙、不占用 EVB USB 串口，不修改 main。详见 [WLT8016 驱动设计及验证边界](docs/wlt8016-driver.md)。

### ADC、PWM、Flash、CAN 外设驱动

新增 `adc.c/h`、`pwm.c/h`、`flash.c/h`、`can.c/h`，统一由 Clock 管理新增外设时钟。SPI 按负责人决定不建立自研封装。四个模块不由当前 main 启动，不分配实际制动输出或存储区域；详细范围、配置约束及验证计划见 [剩余外设驱动](docs/remaining-peripheral-drivers.md)。

已从当前源码树删除旧 src/validation 联合验证、专项自动测试、其专属 Host 测试，以及仅供旧测试使用的 BoardInfo、EvbLed 和 Board_LedsReady。历史源码可由 Git 提交 8ba3b8b 恢复。独立的 tests/timebase_osif_test.c 仍保留，用于正式时间服务和 OSIF 的 Host 回归，不参与 Keil 固件编译。历史说明见 [W1 驱动专项实板验证](docs/w1-driver-validation.md)、[W1 基础运行环境](docs/w1-foundation.md)、[代码质量整改](docs/w1-code-quality-review.md)。旧 Watch 字段、红灯故障指示和按键切换行为不适用当前 main。完整 SDK 集成、真实 AC6 编译及实板结果须重新记录，历史 PASS 不继承。尚未实施正式调度、看门狗运行监督、产品通信协议或制动控制；新增设备和看门狗驱动仍待完整编译及实板验证。

[固件工程认知基线](docs/firmware-engineering-baseline.md)：当前基础驱动验证优先采用直接 API 调用、可观察现象和单步跟踪；正式驱动与测试框架分开，不因简化示例而删除正式驱动契约或异常检查。

## 开发规范

自研 C/H 遵循 [C 语言编码规范](docs/c-coding-standard.md)、[嵌入式模块设计规范](docs/embedded-module-design.md) 与 [固件本地 Skill](skills/firmware-c-development/SKILL.md)。提交前运行 `python tools/check_c_style.py` 并逐文件审查。原版 SDK 不进行格式化。

### LCD 当前评估板入口

当前 main 已替换为 HD26675T / ST7565R LCD 点屏与 UART1 单字符模拟 HMI 验证；先显示棋盘格再显示模拟首页。无需实体按键，上电请求绿色背光并初始化 LCD。**2026-12-09 实板基本点屏通过：硬件同事确认手工转接板原 VCC3V3 / GND 标签互换，按修正标签接线后 LCD 成功显示、串口控制正常。修正标签第6位为 GND、第7位为 VCC3V3，禁止沿用旧接线表。** 具体接线和指令见 [LCD EVB 验证](docs/lcd-evb-validation.md)，历史测量与验收边界见 [LCD 实板验证记录](docs/lcd-evb-bringup-record.md)。当前仓库基线 05d9ff2（实烧 SHA 未单独确认）。此前 Timebase/OSIF 现象为历史入口；Windows GCC 构建与 OpenOCD/ST-LINK 基本链路已实测，完整显示质量及产品级验证仍待完成。

### LCD 显示地址与资料归档

实板照片确认约32行垂直循环错位；已新增起始行候选32及串口 l/L/z，待实板复核。背光混色 j/i/p/s 已提供受板级通道数限制的命令，默认单色，暂不假设多路电流能力。详见 [LCD EVB 验证](docs/lcd-evb-validation.md) 和 [原始技术资料管理索引](docs/references/README.md)。

### LCD 参数收敛 / SPI2

负责人已确认白色背光可用，EV=30 显示可接受。GCC 默认硬件 SPI2（J18-12 SCK、J18-13 SOUT），接线仅移动两根线；软件 SPI 可通过 CMake 选项回退。Keil 工程配置保持不变，使用原 GPIO SPI。详见 [LCD EVB 验证](docs/lcd-evb-validation.md) 最新章节。硬件 SPI 尚待实板确认。
