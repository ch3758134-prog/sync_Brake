# W1 Interrupt / Timer / Timebase / OSIF 专项实板验证

> 历史记录：旧自动验证模块及其专属 Host 测试已从当前源码树移除，原实现可查看 firmware@8ba3b8b32a276a5c4b9f648f006ecaab34cb5e00。以下旧代码路径、测试命令和验收现象仅对应历史版本；当前操作以 README 为准。

基线 firmware@eaa74bb647be9f5a36de04658820e986115abebb。只用于 YTM32B1LE0 EVB Q64 Rev.A，实际制动功率物理隔离。保留正式驱动、时钟、GPIO、IRQ 优先级、CH0 1 ms Timebase 和原有 W1 LED/按键行为。BoardCfg 仅追加 W1 临时测试通道 1/2/3 的分配；正式产品不得沿用。验证逻辑独立在 src/validation/driver_validation.c/.h，已加入 Keil Application 分组。

## 操作

1. 拉取 firmware，重新打开 target/keil/BrakeSync.uvprojx；Keil Rebuild，保存真实 AC6 构建日志。
2. 保持已验证的调试器与 Flash Algorithm 配置。用户自行烧录，J14 LED、J13 按键跳线接通。
3. 复位并连续运行，不单步、不在测试期间暂停、不按按键。启动先自动验证，标称约 2 秒（以 CH0 tick 为基准，不是实测值）。
4. 全部软件判据通过后进入原 W1：绿常亮、蓝 500 ms 翻转、红灭。失败时尝试红灯亮并停驻；若时钟/IRQ 停摆或阻塞接口无法退出，可能全灭/冻结。无正常心跳时应暂停并记录 stage/result，不视为通过。
5. 在 Keil Watch 添加 driver_validation（静态变量，可从 driver_validation.c 调试符号定位）、boot_failure、boot_status、osif_test_ok、ticks。完成后暂停一次读取报告，不能将暂停期间的计时算作物理测量。复位后重新运行。

## 自动测试及判据

| stage | pass_mask 累计 | 测试 |
|---|---|---|
| 1 | 0x01 | NVIC GPIO/pTMR 优先级回读 2/1；GPIO IRQ 禁止、使能读回；嵌套 PRIMASK 保存与恢复，非法 IRQ 参数拒绝。 |
| 2 | 0x03 | CH0 时间持续推进至少 20 tick；时间差边界、OSIF 时间与 Timebase 一致。 |
| 3 | 0x07 | CH1/2/3 并行 10/20/50 ms，CH0 计时 1000 ms；检查未配置启动、零周期、空回调、越界、重复启动、运行中重新配置等拒绝路径。 |
| 4 | 0x0F | 停止 CH2，重复停止拒绝；CH0、CH1、CH3 继续工作，CH2 回调增量为 0。 |
| 5 | 0x1F | CH2 重配 25 ms 并重新启动，其他通道持续运行。 |
| 6 | 0x3F | OSIF 20 tick 延时、空信号量 30 tick 超时、立即投递/获取、饱和拒绝、屏蔽状态禁止阻塞及恢复、裸机 mutex 占位接口、空参数拒绝。 |
| 7 | 0x7F | CH3 ISR 投递信号量，主循环有限等待成功。CH1 ISR 中 Interrupt_CanWait 为 false 已在阶段 3～5 验证。 |
| 8 | 0xFF | 停止已启动的三个验证通道，并额外观察 100 tick：三个回调增量为 0，CH0 继续推进。 |

Watch 正常预期：result=2 (PASS), stage=8, pass_mask=0xFF, cleanup_ok=true。
result=0 未执行，1 执行中，3 失败；失败保留失败阶段。boot_failure=7 表示专项验证未通过（前面既有枚举值保持不变）。

| 观察字段 | 标称期望 |
|---|---|
| irq_priority_gpio / irq_priority_timer | 2 / 1 |
| window_ms[0] / [1] / [2] | 1000 / 400 / 400 tick |
| callback_delta[0][0..2] | 100 / 50 / 20 |
| callback_delta[1][0..2] | 40 / 0 / 8 |
| callback_delta[2][0..2] | 40 / 16 / 8 |
| cleanup_window_ms / cleanup_delta[0..2] | 至少 100 tick / 0, 0, 0 |
| delay_ms | 20～22 tick |
| timeout_ms | 30～32 tick |
| isr_wait_status / isr_post_status | 0 / 0 (STATUS_SUCCESS) |
| isr_wait_ms | 小于 200 tick（正常约 0～50） |

回调计数根据实际窗口 tick/周期计算期望，允许非停止通道 ±2 次采样相位/服务误差且必须有事件；停止通道严格为 0。这是本轮诊断判据，不是产品精度指标。

## 仍需人工测量及未覆盖项

- 绿灯和 pass_mask 证明自动软件判据完成，不证明实际时钟精度、ISR 最坏响应、所有 GPIO IRQ 边沿或安全功能。使用示波器/逻辑分析仪测量蓝灯相邻翻转约 500 ms、完整周期约 1 s；使用独立时间参考，记录实测值。CH0 与 CH1～3 同源，相对计数不能独立证明 1 ms 绝对精度。
- SW1 按下切换为约 250 ms 翻转，再按恢复；SW2 按住常亮，释放恢复。专项测试期间不操作按键。
- 未验证真实 32 位计数回绕、长期/高负载丢 tick、中断抢占最坏时延、独立时钟失效、看门狗、OSIF 无限等待或产品安全。裸机 mutex 不提供线程互斥。轮询停滞保护仅为诊断；OSIF 阻塞本身仍依赖 tick，无独立超时，可能停留在 stage 6/7。
- 失败路径停止已登记启动的测试通道；若硬件/驱动失效不能保证物理停机。无实际制动输出。

## 交付验证状态

本轮只新增验证模块及入口/资源声明、Keil 引用和文档，不改正式驱动实现。已检查改动范围、源文件引用与相关 CMSIS/SDK 接口；未运行完整编译及 Host 测试。真实 Keil、烧录、实板待执行；不能继承历史构建/测试结论。验收时记录 Git SHA、编译日志、Watch 数值、LED 实测和异常现象。
