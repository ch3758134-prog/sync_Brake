# BS-FW-01｜W0 最小 Keil 工程本地候选交付回执
## 决策和授权
负责人本轮明确指令：“使用 SDK 配套启动文件和链接文件，先建立最小 Keil 目标工程”。采纳上一轮方案 A，仅授权最小工程建立；不视为正式架构、其他驱动、真实设备、功率或发布批准。管理 #6 revision 2 仍研究授权，故未创建或修改远端产品分支；依据直接指令在隔离环境生成本地候选 ZIP。BS-MGR 应同步决定、分配正式实施路径并验收，不由专项自验。固定框架仍 436900b4c9d016d571db5948020096f4554d8537；本轮实际重读 embedded-engineering、delivery-engineering、quality-review 和 GOVERNANCE。
## 实际交付
BrakeSync_W0_Keil.zip，100980 bytes，23 文件，SHA-256 c40fe47477592e49d8d65514ba27fcc6c4ef35aef1faebc086284c7525e57006；完整性检查通过。已生成会话私有附件，未把原件或 ZIP 上传公开 GitHub；管理者当前可读取本报告及哈希，不宣称 GitHub 已有产品源码或 ZIP 可跨会话下载。源码基于用户原 SDK 1.5.0 ZIP，16 个原厂文件逐一字节哈希校验，保留许可证，并附 CMSIS Apache 2.0 许可证。无旧 Demo 源码，只有其 Keil 工具配置作为参考。
结构：src/main.c（自研入口）；target/keil/BrakeSync.uvprojx（W0_LE05_NoPower）；vendor/ytmicro/sdk-1.5.0（SDK 原版 YTM32B1LE0_startup_armc.S、YTM32B1LE0_flash.scf、system_YTM32B1LE0.c、共享 startup.c、必要头文件及许可）；docs/vendor-manifest.json、docs/clang-check.json；README.md、.gitignore。
Keil 设置：LE05/Cortex-M0+，参考 MDK 5.43、AC6 6.24、DFP 1.4.0，C11，使用配套 scatter，--entry Reset_Handler，保留 __main；相对路径，原生 ARM 汇编选项参考真实 Demo；移除旧 Demo 的自动构建钩子、--no_startup、诊断屏蔽、自动下载及探针配置。未使用 YCT、GPIO/PWM/CAN/UART/DMA、OSIF 或 RTOS。厂商默认栈 1KiB、堆保留 512B，项目无动态分配。显式 DISABLE_WDOG=1 是 W0 临时非功率构建/调试例外候选，不能推广到正式运行。IDE CLOCK 12MHz 是参考元数据，不是实际系统时钟。自研 main 检查真实 C RW/ZI 对象，设置调试可观察 boot_result（0x50415353 或 0x4641494C）后驻留；不是实际观测结果。
## 验证
- 两个源 ZIP CRC 检查、工程 XML 的源/包含/链接路径、原厂文件哈希及最终 ZIP CRC：通过。
- 初次 C-only 检查发现 devassert.h 缺失，已补齐真实 SDK 文件；最终通过独立 LLVM Clang 17 的 arm-none-eabi / Cortex-M0+ / C11 freestanding 编译，3 个 C 编译单元生成 ARM ELF32 REL 对象，0 错误 0 告警；模拟 __ARMCC_VERSION=6240000 选择条件分支，不是 Arm Compiler 6。命令、退出码及 ELF 头保存在包内。
- Keil AC6 汇编、armlink scatter、可执行产物、目标构建、烧录、运行、实板和 MISRA：未执行/未验证。实际 AC6 链接须核对 SDK 原始 scatter/启动对象符号（包括 0 大小 SAFLIB_RAM、RAM vector、RW/ZI、stack/heap）、__main、无 semihosting 依赖及真实 MAP，不能以 C-only 通过替代。
- 本地动作：解压候选包，Keil 打开 target/keil/BrakeSync.uvprojx，核对 DFP/AC6 和汇编选项，Rebuild all（仅编译）；保留完整日志、AXF/HEX/MAP，待审查。不执行 Download 或连接功率。后续非功率烧录、实板和 WDG 策略须独立授权与验证。
## 待管理处理
请 BS-MGR 接纳负责人已决定的 W0 方案 A，并明确干净产品分支、正式源码路径、许可和实际本地工具验证任务。现有旧分支与 main/management 不变；未进行其他功能实现。成果是本地候选包而非正式版本。真实板型、工具链、SDK 完整许可审查、实际 Keil 构建仍是缺口。