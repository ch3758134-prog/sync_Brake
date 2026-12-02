# BrakeSync — W0 完整 SDK 基础工程

唯一固件分支 `firmware`。目标 YTM32B1LE05 / Cortex-M0+，参考 Keil MDK 5.43、Arm Compiler 6.24、DFP 1.4.0。仅限非功率研发准备，不是发布版本。

## 本地准备

1. 在本地 Git 工程切换到 `firmware`（保留自己的未提交修改，不强制覆盖）。
2. 准备此前用户从云途取得的原始 `YTM32B1LE0_1_5_0.zip`，不要用其他版本或重新打包版本。原件 SHA-256：`07fc1595f0cbb63b6ed78b252d82aa6c337779eaffc478c2cebdf401f135a292`。
3. 在仓库根目录执行（需要 Python 3.10+）：

   ```powershell
   python target/keil/import_sdk.py "D:\Downloads\YTM32B1LE0_1_5_0.zip"
   ```

   路径替换为原 ZIP 的实际位置。导入工具核对原件摘要、CRC、1229 个文件及写入内容；完整导入 `vendor/ytmicro/sdk-1.5.0/`。如果已存在完全一致的 SDK，则只校验，不覆盖。如果不一致则停止，先备份再处理。供应商许可和原始布局完整保留；公开仓库不存 SDK 原件，`.gitignore` 排除本地 vendor。
4. 打开 `target/keil/BrakeSync.uvprojx`，选择 `YTM32B1LE05`。如果本地缺 DFP 1.4.0 或 AC6，请安装合法工具链并核对实际版本。
5. 只执行 Rebuild all target files。保留完整编译日志、AXF/HEX/MAP（若生成）。禁止 Download、调试连接、设备动作及实际制动功率。

## 工程边界

`src/main.c` 检查 RW/ZI 初始化并读取板级观测；`src/bsw/board/board_info.c/.h` 读取复位原始标志和 SDK 推算的时钟值，不重新配置时钟或引脚。保留 SDK 原生 startup / scatter 配套方案，含 ECC、RAM vector、__main；不使用 YCT 生成工程。Keil 仅设 Application、Board、Startup、CMSIS、Device、Drivers 六个逻辑分组。完整 SDK 按原始目录保存，工程视图不映射所有物理目录；暂未使用的驱动通过文件级 Include in Target Build 排除。25 类官方驱动资源就绪；默认启用 7 个 C 单元和 1 个汇编单元，未使用的 58 个 C/汇编文件排除编译。引入外设前独立核对实际依赖、配置和勘误。未初始化 PWM、CAN、UART 或 GPIO，不含制动输出接口。临时 `DISABLE_WDOG=1` 仅限 W0 非功率验证，不作为正式产品策略；IDE CLOCK 12MHz 不是实测时钟。默认堆栈为 SDK 模板值（1 KiB / 512 B），自研代码无动态分配。

## 当前证据

见 `docs/w0-verification.md`。独立 Clang C 单元编译不能替代 AC6 汇编、armlink scatter 链接和 MAP 验证。实际 Keil 构建、烧录、实板、MISRA 及安全验证均 NOT_RUN。原完整候选 ZIP `BrakeSync_Base_Keil.zip` SHA-256 `287bcd0ba7b25c17e057bacca199581b6abd7325ab130f1463242df7723aae5a`，由项目负责人此前从本对话取得；不对外发布。
