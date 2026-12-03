# W1.1–W1.5 基础运行环境（EVB 验证）

> 历史记录：旧自动验证模块及其专属 Host 测试已从当前源码树移除，原实现可查看 firmware@8ba3b8b32a276a5c4b9f648f006ecaab34cb5e00。以下旧代码路径、测试命令和验收现象仅对应历史版本；当前操作以 README 为准。

起点 firmware@9bfbf899289a9c171515d564304c073991978f5d（用户已确认 W0 LED 现象正确）。本轮仅由负责人直接批准的 MCU 基础模块，未实现外部设备、控制算法、制动输出；只用于与制动功率物理隔离的 EVB Q64 Rev.A。

- Board_Config：EVB 的 PTD7/6/5 LED 低有效，PTE0/1 SW1/2 低有效。J14 和 J13 跳线按评估板手册确认；不代表产品引脚。
- Clock：SDK SCU 配置 FIRC 48MHz 标称，Core/Fast/Slow 24/24/12MHz，RWS=1（RM 1.8 §12.3.2，EFM CTRL.RWS 公式）；GPIO 与 pTMR IPC 在启动阶段固定一次，运行不切换（E130001）。SDK 推算值不等于频率实测。CMU 不启用，正式时钟故障监测待设计。
- Reset：保留原始复位原因，不清除；暂不改复位滤波。
- GPIO：表索引通道、方向/参数校验、初始输出回读、实际输入、单 bit 写/翻转、边沿配置及事件读取；E300001/2/3/4：无数字滤波及低功耗唤醒，按位 PSOR/PCOR、写前读标志、软件消抖。慢沿仍可能产生伪中断，未做电气边沿测量；现配置只使能 SW1 IRQ。
- Interrupt：SDK NVIC 初始化及优先级回读、PRIMASK 保存/恢复，pTMR 优先级1，GPIO 2。共享 IRQ 分派，不在 ISR 执行延时/总线事务。
- Timer：pTMR0 四通道周期回调、配置/启动/停止；LE0 SDK pTMR_CLOCK_NAMES=SLOW_BUS_CLK，通道0 为 Timebase 独占，1ms reload=11999。SDK reset 按共享 IRQ 数循环，显式停止并清除所有四通道。其他通道暂未实测。
- Timebase/OSIF：只使用 pTMR 中断计数，原 SDK osif_baremetal.c 保持原件且排除编译；自研裸机适配遵循 SDK osif.h，非线程互斥、信号量计数/超时/ISR 投递。阻塞只允许主循环且 IRQ 开启，误用 void 延时停驻；依赖 tick 持续运行。IRQ 屏蔽超过1ms 或 ISR 超时可能丢 tick，尚未测 WCET，后续运行监督和通信集成需验证；不是安全时钟。暂时仍为 W0 看门狗关闭例外的非功率验证，不推广到正式产品。

## 现场验证
1. 拉取 firmware，关闭旧 Keil 会话后重新打开工程；保留已验证本机 ST-LINK/Flash 设置，若工程同步覆盖，恢复已成功的设置。Rebuild，记录实际日志与 MAP。
2. J14 三路 LED、J13 两按键跳线接通，确认评估板隔离实际功率。用户负责烧录。正常 LED5 绿常亮、LED4 蓝每500ms翻转，LED6 红灭。启动通过条件还包括 OSIF 10ms 延时、空信号量 2ms 超时和投递/获取自检。
3. SW1 每次短按（超过30ms）在 500ms 和 250ms 翻转间切换，保持不重复；SW2 按住蓝常亮，松开恢复。SW3 复位、断电上电恢复初始速度。红亮表示可报告初始化/OSIF自检异常；早期启动、时钟或 tick 停摆可能全灭或冻结，不保证红灯亮。
4. 如需定位，观察 boot_status、boot_memory_ok、boot_board_info、osif_test_ok；标称频率24/24/12MHz。实际精度需仪器测量。

## 当前验证证据
本地使用 LLVM Clang 17，Cortex-M0+ freestanding C11 -Wall -Wextra -Werror，沿用 Keil include 路径和 CPU_YTM32B1LE0/YTM32B1LE0/DISABLE_WDOG=1，模拟 __ARMCC_VERSION=6240000；20 C 编译单元实际通过。Host mock `tests/timebase_osif_test.c` 对 Timebase 初始状态、回绕、信号量立即/超时/饱和和 IRQ 状态保存测试实际通过。Host 非硬件测试。真实 AC6 汇编/链接、MAP、烧录、计时精度、实际 GPIO 与 IRQ 尚未运行。尚未完成 MISRA、故障注入或产品安全验证。未选择正式 Scheduler、Watchdog，不开发 BMA510 或通信模块。
