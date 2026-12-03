# BrakeSync — W1 基础运行环境

唯一固件分支 `firmware`。目标 YTM32B1LE05 / Cortex-M0+；参考 Keil MDK 5.43、Arm Compiler 6.24、DFP 1.4.0。

## 使用

1. 拉取 `firmware` 或下载源码 ZIP，解压至工程目录。
2. 打开 `target/keil/BrakeSync.uvprojx`（Target：YTM32B1LE05）。需要已安装的合法 Keil AC6 和器件包。
3. 执行 Rebuild all target files，保存日志、AXF/HEX/MAP。本轮负责人直接要求由本人在隔离制动功率的 YTM32B1LE0 EVB Q64 Rev.A 上烧录并观察 LED；禁止连接实际制动执行硬件。

官方固件 SDK 资源 V1.5.0 已直接纳入 `vendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/`，不再需要单独执行 SDK 导入脚本。原始 SDK 中两个超过本次接口单文件传输限制的大文件（SVD 调试描述、CMSIS DSP 公共查找表）以无损 `.xz` 保存；当前工程不使用这两项，拉取即可进行 W1 编译。以后需要时可运行 `python target/keil/restore_optional_sdk.py` 恢复原始文件并校验 SHA-256。许可、版本、排除项及哈希见 `docs/sdk-distribution.md`、`docs/sdk-manifest.json`。配置工具、Demo 及带保密限制的 Green Hills 链接文件不纳入公开仓库；不影响当前 Keil 工程引用。原始完整 SDK 由负责人本地保存。

Keil 分组：Application、Board、Startup、CMSIS、Device、Drivers（原厂）、Driver（自研）、Service。SDK 与启动/scatter 未修改。当前默认 21 C / 1 汇编，55 个 C/汇编文件排除。新增 Board/Clock/Reset/GPIO/Interrupt/Timer/Timebase/OSIF，pTMR0 通道0 为统一1ms时间基准，不再使用临时 SysTick。看门狗仍暂关闭，仅限隔离功率的 EVB 验证，非产品策略。

## W1 实测

J14 LED、J13 按键跳线接通。正常 LED5 绿常亮、LED4 蓝每500ms翻转、LED6 红灭。SW1 短按切换500/250ms，SW2 按住蓝常亮、释放恢复；SW3 复位/断电重启恢复初始速度。仅用户操作评估板，不连接实际制动执行硬件。编译及烧录使用用户本机已验证的调试器和 Flash Algorithm 配置；共享工程未写入个人探针配置。

详见 [W1 基础运行环境及验证](docs/w1-foundation.md)（初始 W1 实现记录）与 [本轮代码质量整改](docs/w1-code-quality-review.md)。验证逻辑独立于 main，正常 LED/按键现象及硬件配置保持不变。当前 21 C 独立 ARM Clang 编译检查、26 C/H 机械风格检查、两个 Host mock 测试通过；真实 AC6、MAP、烧录和实板待验证。旧 W0 实测仅对应历史版本。未实施 Scheduler、Watchdog、通信、BMA510 或制动控制。

## 基础驱动专项实板验证

上电先自动执行 Interrupt、Timer、Timebase、OSIF 专项测试，随后才运行原有 W1 LED/按键验证。详细测试方法、Watch 字段及限制见 [W1 驱动专项实板验证](docs/w1-driver-validation.md)。本轮新增测试尚需实际 Keil 构建与实板验收。

## 当前认知与代码优化

详见 [固件工程认知基线及本轮审查](docs/firmware-engineering-baseline.md)。W1 验证状态、旧 IRQ 消费及 GPIO 输入方向契约已整改；前述编译及 Host 记录只对应历史提交，本轮需重新构建与测试。

## 开发规范

自研 C/H 遵循 [C 语言编码规范](docs/c-coding-standard.md)、[嵌入式模块设计规范](docs/embedded-module-design.md) 与 [固件本地 Skill](skills/firmware-c-development/SKILL.md)。提交前运行 `python tools/check_c_style.py` 并逐文件审查。原版 SDK 不进行格式化。
