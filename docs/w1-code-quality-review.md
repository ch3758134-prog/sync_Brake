# W1 自研代码质量整改与回归记录

> 历史记录：旧自动验证模块及其专属 Host 测试已从当前源码树移除，原实现可查看 firmware@8ba3b8b32a276a5c4b9f648f006ecaab34cb5e00。以下旧代码路径、测试命令和验收现象仅对应历史版本；当前操作以 README 为准。

## 范围和依据

基线 `firmware@d05502b78822f7fc4faddb851d43aba60100e0d8`。负责人指出原实现的注释、间隔、变量组织、函数职责及异常处理不符合长期维护要求，并直接批准整改。依照项目 embedded-engineering、delivery-engineering、quality-review 及新增的本地编码/模块设计规范，逐文件复查自研 C/H，不更改厂商 SDK。此次整改不增加产品功能，不修改硬件选型、时钟、引脚、定时器通道、中断优先级、启动及链接配置。

## 代码审查结果

| 对象 | 实际改动或审查结论 |
|---|---|
| main | 独立启动、阶段检查及集中验证故障停驻，记录 `boot_failure` 与 `failure_led_written`。不再持有消抖、心跳及 OSIF 自检实现。|
| W1Validation | 新建 `src/validation/w1_validation.c/.h`，封装阶段验证状态、OSIF 自检、SW1 消抖及 SW2 显示覆盖；不是产品级调度器或通用按键服务。500/250 ms 心跳和 30 ms 消抖目标保持不变。|
| Board / BoardInfo / EVB LED | 初始化顺序、EVB 配置、电平转换不变；板级配置使用明确成员初始化，GPIO 返回值不再被无说明丢弃。`EvbLed_Set` 返回三路写入状态；不能代表灯光实际反馈。|
| Clock / Reset | 参数边界、单位和硬件依据明确注释；保留 FIRC、RWS 及总线分频策略、原始复位标志语义。|
| GPIO | 配置合法性与单引脚初始化独立辅助函数，明确配置生命周期、方向/回读及事件消费责任；保持 SDK 操作和当前引脚分配。|
| Interrupt / Timer | 清楚标注共享 IRQ、优先级、临界区、回调执行上下文、计数范围；不改变定时器资源或 ISR 分派策略。|
| Timebase / OSIF | 明确时间单位、计数回绕、初始化及阻塞约束，保留统一 pTMR 时间源与 SDK OSIF 签名。|
| 测试 | 整理原 Timebase/OSIF mock，新增 W1 验证状态机 mock，保留真实失败证据。|

全部自研 C/H 与 C 测试采用 Allman、4 空格、独立语句/声明、必要空行、中文职责与接口注释；公共 API 注释集中在头文件（SDK 适配实现除外）。新增 `AGENTS.md`、固件本地 Skill、`.clang-format` 与 `tools/check_c_style.py`。本地 Skill 不改变总管理固定框架。机械检查不等同于完整静态分析或 MISRA 审查。

## 回归证据

- `python tools/check_c_style.py`：26 个自研 C/H（含两个 C 测试）PASS。
- Keil XML 实际解析：8 个分组，188 个文件引用、38 条包含路径、scatter 文件存在；默认 21 C + 1 ASM，55 C/ASM 排除。仅为 Application 新增验证模块及对应包含路径，保留其余工程配置。
- Clang 17，`--target=arm-none-eabi -mcpu=cortex-m0plus -mthumb -std=c11 -ffreestanding -Wall -Wextra -Werror -D__ARMCC_VERSION=6240000`，使用 Keil Cads 的全部实际宏/包含路径，逐个编译 21 个 C 源文件为 ARM 对象，返回码全部 0、无诊断。此为独立编译检查，不是实际 AC6 工程汇编/链接。
- GCC C11 `-Wall -Wextra -Werror` 编译并运行两个独立 host 可执行文件，均通过。原 Timebase/OSIF 用例覆盖初始/重复初始化、计数回绕、信号量立即/有限等待、饱和、IRQ 状态恢复；新增 W1 用例覆盖正常心跳、按键消抖与切换、长按、SW2 覆盖、输入/LED 错误、时间回绕及 OSIF 自检调用。使用软件 mock，不模拟 MCU 寄存器。

Host 测试可在安装 GCC 的环境于仓库根目录执行（Bash 示例）：

```bash
SDK=vendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK
GCC_FLAGS="-std=c11 -Wall -Wextra -Werror"
gcc $GCC_FLAGS -Isrc/bsw/driver/timer -Isrc/bsw/driver/interrupt \
  -Isrc/bsw/service/timebase -I"$SDK/rtos/osif" -I"$SDK/platform/devices" \
  tests/timebase_osif_test.c src/bsw/service/timebase/timebase.c \
  src/bsw/service/timebase/osif_adapter.c -o /tmp/timebase_osif_test
/tmp/timebase_osif_test
gcc $GCC_FLAGS -Isrc/bsw/board -Isrc/bsw/service/timebase -Isrc/validation \
  -I"$SDK/rtos/osif" -I"$SDK/platform/devices" tests/w1_validation_test.c \
  src/validation/w1_validation.c -o /tmp/w1_validation_test
/tmp/w1_validation_test
```

## 尚未验证和后续

真实 Keil AC6 汇编/链接、MAP、评估板运行、频率精度及产品安全尚未验证。W1 首次实现也未收到用户实板通过反馈。仍须验证 GPIO 边沿与共享 IRQ、定时器各通道、长临界区丢 tick、OSIF 阻塞上界和正式看门狗监督。SW1 的软件验证依赖累计边沿及轮询电平，不能作为严格的单次边沿时间戳或完整消抖产品方案。看门狗关闭、故障停驻及红灯观测仅为非功率 EVB 验证，不得接入真实制动功率。未实施 Scheduler、Watchdog、通信或 BMA510。`.clang-format` 参考配置未实际调用格式化工具；本轮源码按规范人工整理并运行有限规则检查。现场沿用 W1 原验收现象，若异常可查看 `boot_failure` 和已有诊断变量。
