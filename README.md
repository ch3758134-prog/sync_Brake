# BrakeSync — W0 基础工程

唯一固件分支 `firmware`。目标 YTM32B1LE05 / Cortex-M0+；参考 Keil MDK 5.43、Arm Compiler 6.24、DFP 1.4.0。

## 使用

1. 拉取 `firmware` 或下载源码 ZIP，解压至工程目录。
2. 打开 `target/keil/BrakeSync.uvprojx`（Target：YTM32B1LE05）。需要已安装的合法 Keil AC6 和器件包。
3. 执行 Rebuild all target files，保存日志、AXF/HEX/MAP。本轮负责人直接要求由本人在隔离制动功率的 YTM32B1LE0 EVB Q64 Rev.A 上烧录并观察 LED；禁止连接实际制动执行硬件。

官方固件 SDK 资源 V1.5.0 已直接纳入 `vendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/`，不再需要单独执行 SDK 导入脚本。原始 SDK 中两个超过本次接口单文件传输限制的大文件（SVD 调试描述、CMSIS DSP 公共查找表）以无损 `.xz` 保存；当前工程不使用这两项，拉取即可进行 W0 编译。以后需要时可运行 `python target/keil/restore_optional_sdk.py` 恢复原始文件并校验 SHA-256。许可、版本、排除项及哈希见 `docs/sdk-distribution.md`、`docs/sdk-manifest.json`。配置工具、Demo 及带保密限制的 Green Hills 链接文件不纳入公开仓库；不影响当前 Keil 工程引用。原始完整 SDK 由负责人本地保存。

Keil 分组：Application、Board、Startup、CMSIS、Device、Drivers。保留原生启动、scatter、ECC、RAM vector、__main；保留系统时钟复位配置及复位/时钟观测，仅增加 GPIO 模块时钟、三个用户 LED 和 W0 专用 SysTick 心跳。默认 10 C / 1 汇编，56 个 C/汇编文件排除。未实现制动输出；`DISABLE_WDOG=1` 仅限 W0 非功率验证，非产品策略。

初始 W0 的静态和独立 ARM Clang 检查见 `docs/w0-verification.md`，负责人已经报告现场 Keil 构建通过。当前新增 LED 版本的 10 个 C 单元通过独立 ARM Clang 检查（-Werror），本版本真实 AC6 构建、MAP、烧录、实板和 MISRA 仍待验证。

## W0 LED 启动验证

仅使用 EVB Q64 Rev.A 用户 LED，检查 J14 三个 LED 跳线接通。正常：LED5 绿灯常亮，LED4 蓝灯约 500 ms 亮 / 500 ms 灭，LED6 红灯熄灭。可报告的启动/时钟/SysTick 配置异常：红灯亮、绿蓝灯灭。GPIO 初始化失败或更早启动失败时灯态可能不确定。SW3 复位及断电重新上电后应重复正常现象。测试板不得连接制动功率。心跳验证基本执行与时间基准活动，不证明实际时钟精度或安全机制；本轮 SysTick 仅用于测试，不作为正式 W1 调度选型。
