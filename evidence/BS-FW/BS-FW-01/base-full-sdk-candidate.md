# BS-FW-01｜完整 SDK 基础工程修正交付
## 负责人决定与范围
负责人明确最小工程应包含完整 SDK、准备芯片资源，要求调整现有 W0；本轮按该决定制作独立本地候选，不修改历史分支，不变更产品要求、安全及正式实施权限。W0 原生启动/链接选择保持不变。重新读取固定框架 embedded-engineering、delivery-engineering、quality-review。
## 交付
BrakeSync_Base_Keil.zip，5449588 bytes，SHA-256 287bcd0ba7b25c17e057bacca199581b6abd7325ab130f1463242df7723aae5a，1237 个文件，ZIP CRC 检查通过。包为用户当前会话附件，不公开上传原厂资源或源码；不宣称其他会话可直接取得 ZIP。
- vendor/ytmicro/sdk-1.5.0/ 恢复用户上传 SDK ZIP 原有完整层次及全部 1229 个原始文件，逐字节核对一致，包含 SDK 配置、CMSIS Core/DSP、platform/devices、25 类官方驱动、OSIF、YCT 示例及原有许可。无厂商修改、无 Demo 应用代码复用；YCT 与其他工具链资源只保存，不作为本构建依赖。
- target/keil/BrakeSync.uvprojx 为 Base_LE05_NoPower，32 个分组、168 个实际文件引用；C/汇编 8 个默认启用，58 个暂排除；24 个分组显式 IncludeInBuild=0。公开头及实际 include 路径已配置；未启用模块后续还需依赖、配置、勘误、编译和实测核对，不能宣称即插即用。
- 自研 src/main.c 和 src/bsw/board/board_info.c/.h；Clock、RCU、Interrupt SDK 已加入默认构建。main 检查 RW/ZI 初始化及读取复位原始标志和 SDK 推算的 core/fast/slow clock Hz；不清除标志、不重新配置时钟、不初始化 GPIO/PWM/CAN 等输出、无制动输出接口。clock_valid 为观测有效性而非硬件安全许可。具体时钟和引脚尚未冻结。无 OSIF/RTOS 或 DSP 默认编译。
- 使用原生 ARM SDK startup/scatter、C11、AC6 6.24/DFP 1.4.0 参考配置，保留 W0 临时 DISABLE_WDOG=1 例外，仅限初始非功率验证；正式监督策略待研究。无自动下载。
## 证据与边界
原始 ZIP CRC、SDK 全文件一致性、Keil XML 路径、全部 include/scatter 路径及组排除属性检查通过；实际用 LLVM Clang 17 Cortex-M0+ freestanding C11 编译默认 7 个 C 单元，0 error/0 warning（模拟 __ARMCC_VERSION，非真实 AC6）。包内 docs/sdk-manifest.json、docs/verification.json 提供逐文件哈希、分组与实际命令日志。真实 Keil 对组属性的解析、ARM 汇编、链接、MAP、实板、MISRA 未验证。首次在 Keil 打开 target/keil/BrakeSync.uvprojx 后只 Rebuild，核对默认排除模块、完整日志和产物。不进行烧录和实体操作。
## 管理
#6 revision 2 尚未同步正式产品分支授权；本轮仅本地候选交付、专属成果回执。BS-MGR 应读取本决定及成果，确定正式工程路径、依赖许可和本地构建任务；无需人手工搬运本报告。