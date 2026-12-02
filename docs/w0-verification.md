# W0 基础工程落位验证（BS-FW-01，revision 3）

## 来源及许可
- 管理授权：Issue #6 revision 3 / epoch 1；firmware 起点 ca0abd1eb843c456a21902300b14778286583a3c；管理 da0e2f9aaf0d298795d84833a4b27bdc617e91ed。
- 本地候选 BrakeSync_Base_Keil.zip，SHA-256 287bcd0ba7b25c17e057bacca199581b6abd7325ab130f1463242df7723aae5a；CRC 通过，实际恢复原自研三个文件及 Keil 工程，未修改其内容。仅新增本地依赖导入、忽略配置、说明及本验证记录。
- 用户提供原始 SDK YTM32B1LE0_1_5_0.zip，5407125 bytes，SHA-256 07fc1595f0cbb63b6ed78b252d82aa6c337779eaffc478c2cebdf401f135a292，sdk.json version 1_5_0，1229 个文件。SDK LICENSE.md 为 BSD 三条款式许可；CMSIS Core 文件示例为 Apache-2.0，SDK 还含 DSP、配置生成模板、示例、OS 适配及其他资源。未完成逐组件再分发审查，故本次不提交任何供应商原件；仅在用户合法持有的本地 SDK 上构建，保留所有原始许可。原件来自用户此前下载的云途用户中心：https://account.ytmicro.com/ 。

## 本轮实测（隔离目录，无实体设备）
| 项目 | 结果 |
|---|---|
| 原始候选和 SDK ZIP SHA-256 / CRC | PASS |
| 全新目录执行 import_sdk.py | PASS，1229 文件逐字节比对 |
| 相同 SDK 重复导入 | PASS，只校验 |
| 其他 ZIP | PASS，拒绝错误哈希 |
| 已存在被修改的 SDK | PASS，拒绝覆盖 |
| Keil XML 文件引用 | PASS，168 条均存在 |
| C include 路径及配套 scatter | PASS，31 条及 scatter 存在 |
| 分组属性静态解析 | PASS，32 组，7 个 C / 1 个汇编默认启用、58 个 C/汇编排除 |
| 独立 ARM C 单元检查 | PASS，7/7，零错误零告警 |
| Keil AC6 汇编 / 链接 / MAP / Target Build | NOT_RUN |
| 烧录 / 运行 / 实板 / MISRA / 安全验证 | NOT_RUN |

实际编译器：LLVM Clang 17.0.0 (10999b6d034fe318f3d56c83bddb6572593a8bb0)，模拟 __ARMCC_VERSION 条件宏，非实际 Arm Compiler 6。每个以下源文件使用同一组命令参数，-c 后接源文件路径，-o 后接隔离临时对象路径，返回码均 0，stdout/stderr 无内容，生成 ELF 对象。未运行汇编或链接。真实 uVision 分组语义仍需本地验证。

```text
clang --target=arm-none-eabi -mcpu=cortex-m0plus -mthumb -std=c11 -ffreestanding -Wall -Wextra -DCPU_YTM32B1LE0 -DYTM32B1LE0 -DDISABLE_WDOG=1 -D__ARMCC_VERSION=6240000 -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/devices -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/devices/common -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/devices/YTM32B1LE0/include -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/devices/YTM32B1LE0/startup -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/CMSIS/Core/Include -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/inc -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/rtos/osif -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/CMSIS/DSP/Include -Isrc/bsw/board -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/src/acmp -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/src/adc -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/src/clock/YTM32B1Lx -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/src/crc -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/src/dma -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/src/ee_emulation -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/src/emu -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/src/etmr -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/src/fee -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/src/flash -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/src/flexcan -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/src/i2c -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/src/lptmr -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/src/pins -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/src/power/YTM32B1Lx -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/src/ptmr -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/src/rcu -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/src/rtc -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/src/spi -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/src/tmu -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/src/uart -Ivendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/src/wdg -c <source> -o <object>
```

- `src/main.c`: exit 0; no diagnostics
- `src/bsw/board/board_info.c`: exit 0; no diagnostics
- `vendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/devices/YTM32B1LE0/startup/system_YTM32B1LE0.c`: exit 0; no diagnostics
- `vendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/devices/startup.c`: exit 0; no diagnostics
- `vendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/src/clock/YTM32B1Lx/clock_YTM32B1Lx.c`: exit 0; no diagnostics
- `vendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/src/interrupt/interrupt_manager.c`: exit 0; no diagnostics
- `vendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/src/rcu/rcu_driver.c`: exit 0; no diagnostics

## 后续真实构建
本地按 README 导入完整 SDK、核对 MDK / DFP / AC6，Rebuild only。回传精确 Git SHA、本地工作区状态、实际工具版本、完整日志与 AXF/HEX/MAP（若生成）。核对 Reset_Handler、RAM vector、ECC、__main、RW/ZI、stack/heap 和未解析符号。禁止设备连接、烧录、实际制动功率。看门狗关闭仅 W0 临时例外，不宣称产品安全。
