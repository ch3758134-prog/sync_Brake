# R10–R11 校准计算与真实耗时测量第一阶段

基线5719944f77f7b672641aca290b2a9b443f1dcb7b，R09 CI 48749977448 success。R08实板核心通过，L10正常/活动取消仍待补测。实际功率禁止。

## R10
新增纯C SensorCalibration 六面均值拟合及定点校正，公式 bias_twice=P+N，span=P-N，corrected=(2*raw-bias_twice)*1000/span 对称舍入。输入为外部已知夹具六面原始mg均值，顺序+X,-X,+Y,-Y,+Z,-Z；不是自动识别姿态。范围检查及交叉轴50mg仅为研究筛选，不是BMA510量产规格或标定验收容差。拒绝不修改输出，半mg偏置保留，整数运算有界。Host测试覆盖独立测点、错误面、交叉轴、非法数值、同址及半mg偏置。现有诊断c命令、LCD、原始采样及Flash参数不改。模块当前未接入采集链，不发布批准标定。后续在夹具采集原始样本、核对温度、夹具精度、传感器身份、增益与零偏容差，再在滤波前校正且避免MotionObserver二次偏置补偿。车辆安装向量与器件校准独立，方向/停车仍UNKNOWN；禁止上电零点代替器件偏置。标定版本及独立存储分配待硬件确认，现有2KB DFlash最后两扇区用户参数保持原样，不占用前两扇区。实际标定表仍未批准。

## R11
SDK依据 vendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/drivers/inc/ptmr_driver.h 与 src/ptmr/ptmr_driver.c：支持32位倒计数、原始计数读取、关闭通道中断；现有Timer使用慢速总线12MHz（Board_ClockConfig），CH0为1ms ISR，CH1此前未分配。本次增加独占自由倒计数CH1，TSV=UINT32_MAX、无链式、无通道中断；启动读回及有限自检，失败日志UNAVAILABLE并不输出虚假有效统计。无需改引脚；共享同一时钟源，不是独立振荡器。两次读数间隔必须小于完整回绕约358s（12MHz假设），禁止用于超长阻塞或安全监督。计数差无符号自然回绕，换算us；在主循环测量LCD任务、参数维护任务、整个业务循环区间，另记录维护任务硬件耗时减软件tick耗时的最大正差。后者含1ms量化/读数顺序误差，不直接等同丢失中断数；较大差值提示ISR时基可能低估。实际Flash期间计数器是否继续、频率和时钟误差需实板验证。现有Timebase、LCD传输和Flash同步擦写未修改，当前只建立测量手段，不声称已优化或满足实时性。统计开销、日志队列负载也要实测。CH1不是安全看门狗。

每秒新增 [HW TIME] lcd/store/loop/tickDiff（us，窗口最大值）。loop不含周期报告本身，包含其他任务及测量开销；与原[SCHED]和[R09 TIME]对照。实板验证：启动COUNTER READY；静态与移动BMA510，a/h切页，连续按键调级触发自动保存；记录两类时基、采样间隔和drop。单次保存与不保存分开比较；若有逻辑分析仪可用后续专用GPIO标记交叉测量（本轮无新GPIO）。补W2 L10正常p（1630/399）及运行中P（S3 REQ0）；原有LCD/按键/保存仍应正常。若UNAVAILABLE或计数异常，不将零当通过。待测量后才确定LCD绘图分片、Flash安全维护窗口或更换时间基准；不能盲目调整25ms超时。本次没有启用任何实际PWM、ADC或制动执行，不改SDK/Keil。

## R11.1 实板证据 2026-12-11

用户提供串口附件“粘贴的文本 (1).txt”，98674字节，1679行，SHA256 6e536e2f493846f7441f4319f7c5b60431fd1e38bf226161cae6028e9cd49080。对应候选基线39664c78cea474cd75b5c73265e75b5c46e5ef27，CI 48751199785 success；日志不包含独立烧录SHA/Verify证明。本文归档统计及关键原始行，不复制完整附件。

- 启动COUNTER READY; CH1、STORE FLASH LOAD OK、LCD TX OK、BMA510 INIT OK。163个ACC TIME/SCHED/R09 TIME/HW TIME/PRODUCT统计窗口；软件时基ACC窗口累计163054ms（不能作为准确墙钟时长）。
- 报告采样率95–99Hz，窗口均值97.742Hz；ACC读取和健康检查最大2ms、采样间隔最大27ms；SCHED lcdMax最大16ms、loopMax 17ms、logMax 1ms、drop全部0。98条STABLE、65条UNSTABLE，不代表车辆停止/行驶分类。
- R09调用间隔最大27ms，late累计742，overrun累计9（7个窗口）；其中3次发生于没有Flash写入的报告窗口（store为20/24us），其余6次位于Flash保存窗口。按窗口共现分析，不将各任务最大值相加或断言每次超限的唯一原因。
- CH1窗口最大lcd=16541us、store=5823us、loop=17371us、tickDiff=3823us。最初28个近静态窗口LCD为87–3295us（含初始刷新），loop 3539–5244us，业务间隔10–14ms，无超限；动态阶段LCD任务通常约11.8–12.1ms，页面/等级刷新可达15–16.5ms。当前统计包含绘制、命令、按键、传输，尚未分离各子任务，不得将LCD全部耗时归咎于SPI。
- 14次AUTO SAVE OK，153条NVM IDLE、10条PENDING；13个含保存的硬件统计窗口，store最大值5806–5823us，tickDiff最大值2818–3823us；无保存窗口store/tickDiff为20或24us。约5.8ms保存期间软件tick仅推进2–3ms（依据同窗口最大值差及代码语义），差值含量化及测量边界误差，不能当作精确丢失中断计数。支持CH0 ISR累计时基少计的判断，CH1能观测到较长耗时，但未用独立仪器确认绝对频率或Flash各阶段行为。
- 163条真实PRODUCT均STATE=2 F=00 REQ=00000、BRK/I/V=NA，DIR=UNKNOWN REF=NONE。物理功率未验证；无新实际标定，CAL STATE=0。
- 两次W2 L10正常模拟均DONE PASS，STEP700、PEAK1630、ON399、FAULT0、FAIL0、最终REQ0；两次均已完成，R08等级10正常实板缺项关闭。大写P在第二次完成后收到CANCEL IGNORED; NOT RUNNING，运行中取消仍待实板证据。本轮未重复故障注入，上一轮证据保留。

关键日志（原始行）：

```text
[HW TIME] COUNTER READY; CH1
[R09 TIME] gapMax=00026ms late=00005 overrun=00001
[HW TIME] lcd=000016541us store=000000020us loop=000016628us tickDiff=000000020us
[HW TIME] lcd=000013961us store=000005807us loop=000015965us tickDiff=000003807us
[R09 TIME] gapMax=00026ms late=00007 overrun=00002
[HW TIME] lcd=000015311us store=000005809us loop=000017230us tickDiff=000003809us
[HW TIME] lcd=000015689us store=000005823us loop=000016964us tickDiff=000003823us
[R08 SIM] DONE PASS; NO POWER
[R08 SIM] S=2 W=2 L=10 STEP=700 REQ=00000 PEAK=01630 ON=399 FAULT=000 FAIL=0
[R08 SIM] CANCEL IGNORED; NOT RUNNING
```

## R11.2 整改设计方向（未实现）

优先修复时间服务与任务阻塞，不改制动力映射、不提高25ms超限阈值掩盖问题。
1. 核查Timebase调用上下文及SDK CH1计数行为；优先研究基于自由计数差及余数累积的单调毫秒服务，覆盖计数回绕、并发读取、初始化失败、长时间停顿与时钟约束，保持32位毫秒接口及单位。约358s硬件回绕要求在更短间隔采样；不可将软件回绕扩展当作独立安全监督。需先Host边界测试，再实板及外部测时交叉验证；保留CH0作对照直至验收。
2. LCD绘制与传输分开测量，避免将整帧绘制、多轴绘制和SPI传输堆在同一次业务间隙。优先使用局部刷新/分步绘制及既有逐页传输；不牺牲产品交互、不盲目提高SPI频率、不将阻塞I2C/SPI搬进ISR。保留实体键、自动保存、页面及故障提示。
3. Flash保持事务提交与掉电保护设计；同步写入仍是阻塞任务。明确维护许可和业务调度窗口，不能仅以加速度稳定或无Brake样本宣称车辆停车；正式运行条件、写入延迟及掉电保持需独立设计与验证。当前EVB实际功率始终禁止。
4. 下一累计验证以实际硬件时间下业务调用间隔、任务耗时、采样新鲜度、UART drop及参数保存恢复为依据。暂定台架目标：动态LCD与正常参数操作下零>=25ms超限，继续减少>10ms延迟；这是阶段验证目标，不是量产实时性要求或WCET保证。实板取消测试可并入，不为此单独烧录。实际制动执行仍禁止，R12须在时基及调度整改验证后推进。

本次仅归档与设计方向，不修改固件。
