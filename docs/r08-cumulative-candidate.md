# R08 累计LCD固件隔离制动候选集成

基线 25cdbdb59185bb4a880f4667c1ba7c660508d197；前一完整CI 48745805211 success。GCC默认LCD固件保留真实BMA510、按键、LCD、Flash、原串口指令。新增板内开环序列，无需PC专用工具，不启用实际功率。PIL保留原协议和合成参数，不与R08参数表混同。Keil/SDK/板级/存储格式不变。

## 数据与运行

StudyProfile 为R05合成六档十级独立字段表，ID 0x52303501仅用于研究选择，不修改产品NVM语义ID；720字节字段数据，不是产品标定。正常/故障序列启动时快照当前RAM档级，之后的按键修改及自动保存保持原行为，仅下一次序列采用新值。未配置、存储故障或已运行时拒绝启动。真实状态仍独立，不以模拟请求改变LCD产品状态、真实REQ或LED；真实传感器故障也不会伪装为模拟故障。始终物理隔离制动功率。

CandidateBench 每次最多一步，不阻塞、不追赶；真实调度间隔>=50ms终止序列并清除虚拟请求。虚拟时间10ms/步，共700步，实际耗时随主循环负荷变化。滤波后合成XYZ输入与合成Brake进入现有MotionObserver、BrakeInput、Proportional_Step；不调用全局Acceleration_Init/Update、不写真实BrakeInput或NVM。该试验不验证滤波及电气输入驱动、不是动力学闭环（闭环仍用PC离线研究）。序列：前1s释放，1–2s 100mg、2–4s 300mg、4–5s 600mg，5–7s释放；故障版2.5–3s模拟加速度质量FAULT，事件内恢复后仍拒绝候选直至释放。该行为只验证当前隔离候选，不定义量产降级。每秒报告独立[R08 SIM]，S=1运行/2完成/3取消或超时，W/L快照、STEP、REQ、PEAK、ON非零请求步数、FAULT故障步数、FAIL断言位。正常ON399，故障ON149、FAULT50，结束REQ0、FAIL0。DONE PASS为序列断言，不是实车安全验收。

## 现场操作

使用原默认gcc-debug，BRAKESYNC_PIL=OFF、BRAKESYNC_LCD_HARDWARE_SPI=ON，构建BrakeSync_Base.hex，按原流程烧录验证并保留DFlash（禁止全片擦除）。现有接线不变，串口115200 8N1，原串口助手即可。实际制动负载禁止连接。
- LCD选择重量档及等级，等待自动保存完成；发送p，观察START NORMAL及DONE PASS，最终STEP700/REQ0/ON399/FAULT000/FAIL0。
- 等级1、5、10分别重复p；同重量档峰值应非降；例如重量档3合成峰值预计827/1218/1706（以实际计算和日志为准，非PWM）。
- 发送j，观察故障试验DONE PASS，ON149/FAULT050；真实PRODUCT REQ始终00000，BRK/I/V=NA，LCD仍TEST。
- 发送p后发送大写P，观察S3且REQ0；之后可重新启动。运行中仍可使用实体按键（当前试验档级快照不变）、观察真实加速度页面a，返回h。核对原有m/b/g/c及自动保存、重启恢复、SCHED/ACC TIME；若ABORT TIMING，记录日志，不修改阈值绕过。
- Host集成回归覆盖全部60档、正常及故障、取消、调度超时与真实路径REQ0。尚需CI及实板证据。

## 尚未关闭
本轮是累计固件开环算法联调，不是正式制动控制入口。真实Brake、电压电流、产品安装校准、停车倒车、故障降级与执行器标定仍未完成；不产生PWM、不授权实车控制。真实控制与合成状态隔离；后续用统一参数合同及真实输入适配逐步替换，避免把仿真入口作为量产功能。

## 实板验证记录 2026-12-11

- 对应代码基线 558cc70395c964a7a76a9db6db1514fcb5bd681c，CI 48746890206 success。用户提交串口日志，出现R08特有指令及报告，日志本身未包含烧录SHA或启动/Verify记录，不独立证明镜像字节一致。
- 原始附件“粘贴的文本 (1).txt”，51078字节，873行非空文本记录（末尾无完整报告组），SHA256 ac4548d8952f5efce509dd0bd6bee4cc196f96dfc9a9e54b0a43509b623af81a。本记录归档核算结果、关键行和原始附件摘要值，未将完整附件复制到GitHub。
- 共96个ACC TIME、96个SCHED和96个PRODUCT报告。报告采样频率95–99Hz，均值97.958Hz；ACC TIME窗口1000–1016ms；readMax 2ms、healthMax 2ms、gapMax 24ms、lcdMax 16ms、logMax 1ms、loopMax 17ms（均为各窗口报告值最大值），串口drop全部0。89条STABLE、7条UNSTABLE，不代表停车状态。正常静态窗口约98–99Hz，按键/保存期间出现采样间隔增加及模拟步数延后，不是硬实时或Flash最坏耗时证明。实际时间计数可能受Flash关中断影响。
- 96条PRODUCT均W=2 STATE=2 F=00 REQ=00000 BRK/I/V=NA，DIR=UNKNOWN、REF=NONE；真实路径未发布非零逻辑请求。物理功率关断仍未通过实际负载验证。
- 3次正常启动、1次故障启动，4次DONE PASS，无DONE FAIL或ABORT TIMING。试验使用重量档2（1.5–2.0T），而非操作说明的重量档3。根据当前study_profile表和Proportional_Step整数公式独立核算，Minimum=130，deadband=25mg，gain分别1080/1760/2100/2610。

| 试验 | 100mg | 300mg | 600mg | 峰值实测 | ON | FAULT | 结论 |
|---|---:|---:|---:|---:|---:|---:|---|
| W2 L1 正常 | 211 | 427 | 751 | 751 | 399 | 0 | PASS |
| W2 L5 正常 | 262 | 614 | 1142 | 1142 | 399 | 0 | PASS |
| W2 L7 正常 | 287 | 707 | 1337 | 1337 | 399 | 0 | PASS |
| W2 L10 故障 | 325 | 847 | 不适用 | 847 | 149 | 50 | PASS |
| W2 L10 正常 | 325 | 847 | 1630（理论） | 未测 | — | — | 待验证 |

全部已完成试验FAIL=0，释放后REQ=0。L1试验最后一次S1报告STEP669，下一行组之前有DONE PASS且此前ON399、REQ0；随后立即开始L5，故L1没有单独S2报告，不得捏造该行。

关键日志（原文）：

```text
[R08 SIM] S=2 W=2 L=07 STEP=700 REQ=00000 PEAK=01337 ON=399 FAULT=000 FAIL=0
[R08 SIM] S=1 W=2 L=01 STEP=474 REQ=00751 PEAK=00751 ON=374 FAULT=000 FAIL=0
[PRODUCT] W=2 L=03 STATE=2 F=00 REQ=00000 AX=+X PROJ=-00001 BRK/I/V=NA
[R08 SIM] S=1 W=2 L=05 STEP=413 REQ=01142 PEAK=01142 ON=313 FAULT=000 FAIL=0
[PRODUCT] W=2 L=08 STATE=2 F=00 REQ=00000 AX=+X PROJ=-00001 BRK/I/V=NA
[R08 SIM] S=2 W=2 L=05 STEP=700 REQ=00000 PEAK=01142 ON=399 FAULT=000 FAIL=0
[R08 SIM] S=1 W=2 L=10 STEP=364 REQ=00000 PEAK=00847 ON=149 FAULT=050 FAIL=0
[R08 SIM] S=2 W=2 L=10 STEP=700 REQ=00000 PEAK=00847 ON=149 FAULT=050 FAIL=0
```

- 试验期间RAM等级变化而模拟仍保持启动档级快照；8次AUTO SAVE OK，88条NVM IDLE和8条PENDING。证明此次日志内并行配置、保存和隔离试验正常；未看到本次重新上电恢复证据。用户在上一回复验收表勾选原有功能正常，但串口不能独立证明LCD页面实际像素或每个按键的物理动作。
- 3次START DENIED均处于前一试验尚在运行时（一次紧邻DONE PASS）；现有实现正确拒绝重入，但提示不区分BUSY、未配置、存储故障。一次CANCEL COMMAND在故障序列S2完成后出现，后续仍S2；不是取消正在运行的试验，实际运行中取消待测。已完成的S2报告连续重复，属于现有周期日志设计。后续R09可改善命令反馈与结束报告去重，本次不改固件。
- 验收结论：R08正常比例计算、等级差异（L1/L5/L7）、合成故障、参数快照、并行保存和真实路径隔离在实板日志中通过；等级10正常序列、运行中取消尚缺实板证据。补测仅需当前W2设置L10，等待IDLE后发p，等DONE PASS并收到S2；再发p，看到REQ非零后发大写P，验证S3、REQ0。原有页面/重启恢复若未实际执行则仍未验证；无需为补测重新烧录。R09正式业务入口及真实输入/执行保护/标定仍是后续开发事项，实际功率持续禁止。
