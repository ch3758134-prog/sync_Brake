# BS-FW-01｜SDK 1.5.0 接收及首次源码审查
记录 2026-12-01T07:42:12Z / epoch 1 / revision 2。用户本轮直接提供五份原件。仅研究，不是架构批准或代码实施。公开成果仅记录文件标识、摘要校验值和自主工程判断，不上传原件、SDK 源码、受限文档正文或私有文件标识。
## 1. 真实输入证据（供 #5 回读）
|原文件名|字节|SHA-256|
|---|---:|---|
|YTM32B1LE0_1_5_0.zip|5407125|07fc1595f0cbb63b6ed78b252d82aa6c337779eaffc478c2cebdf401f135a292|
|YTM32B1LE0x数据手册_v2.0.pdf|1047627|c8e78ce4d47c2329aca7b310a3c76023dd369a03545d68966bdb2a31266762fa|
|YTM32B1LE0x_RM_v1.8.pdf|3704378|7c96d7f1bf1db8b44e03d4218acfbe051959dbf24eb35e14d67b74048d9cddb5|
|Cortex-M0+_Software_Developers_Errata_Notice_v4.pdf|97484|2bdc36cd0e3f8b1d17d03cf03245e1c98224ef1ae138ef04dc9bb42a1fdf0daa|
|YTM32B1LE0_Errata_Sheet_v1.8.pdf|290692|749b3afe3fbfd45af821f7483d1b76b1a1cf03d986f92c76bbc09c09eb6e5d30|
从上传文件字节实际计算；ZIP testzip 返回 None，1526 条目（1229 文件），解压逻辑长度 28770101 bytes。内部 sdk.json 确认 1_5_0，toolVer 字段 2.4.0（不推断为最新 YCT 或唯一兼容版本）。DS Rev2.0 2025-03-04、RM Rev1.8 2025-08-29、云途 Errata Rev1.8 2026-09-01、Arm Errata v4。页数 45/605/37/9。文件获得不等于实物身份、官方签名或实际安装确认。
## 2. 软件包结构与复用判断
SDK 有真实 CMSIS、devices、drivers、YCT 配置/生成模板、47 个 .yct 示例。rtos 目录仅见 OSIF 裸机及 FreeRTOS 适配文件，不能推断完整 FreeRTOS 内核随包提供。SDK 根 LICENSE.md 为 BSD-3-Clause 形式，允许有条件再分发；CMSIS/第三方/模板分别核对许可，不把整个 ZIP 自动判为可公开。原始 PDF 不上传。#5 的 SDK 原件缺失已解除，实际工具链与实物仍待核验。
## 3. 首次源码级审查结果（只读）
- 官方 HelloWorld 示例使用 YCT 配置、生成头文件和 SDK 时钟、引脚、打印服务。示例说明针对 EVB Q64，Keil MDK 5.36+、GCC 10.3+、IAR 8.40+；J-Link 条件与用户历史 ST-Link 不等同。包中未找到现成 uvprojx/uvproj/ewp，需从 .yct 生成或建立经审查的工程。
- LE0 device 目录具备 ARM/GCC/IAR/GHS 启动文件、寄存器头、SVD 和链接文件；ARM 启动包含 SRAM ECC 初始化、SystemInit、C 运行库入口。YCT 另有链接与启动生成模板；两套路径须选择一致的一套，不能混用向量和链接符号。
- ARM LE0 flash scatter 文件说明 PFlash 128KB、DFlash 2KB、SRAM 16KB，实际料号确认前只用于候选 LE05 资源预算。默认 stack 1KB、heap 512B，均为模板值，不作为项目资源证明；按质量规范审查 heap、栈和 MAP。
- SystemInit 通过 DISABLE_WDOG 控制关闭看门狗，system_YTM32B1LE0.h 默认值为 1。项目需显式确定启动看门狗与监督策略，不能默默继承；SystemCoreClockUpdate 函数体为空，实际频率需依 clock manager 获取并验证。
- FEATURE_OSIF_USE_SYSTICK 在本设备 features 头中为 1；裸机 OSIF 实现 SysTick_Handler、毫秒计数及等待，可能懒初始化，必须在目标工程核对 OSIF 初始调用及所有阻塞超时。不另建冲突的 SysTick ISR。建议独立 pTMR 调度时间基准与 OSIF 超时所有权，或在审查后共享统一时间基准；候选非冻结。pTMR 官方示例可用于验证通道/中断；例程 ISR 中打印只为演示，不用于实时控制。
- 已见 SDK API/源码覆盖 pins、clock、interrupt、DMA、FlexCAN、UART、SPI 主/从、I2C、ADC、pTMR、lpTMR、eTMR PWM/IC/OC、Flash、FEE/EE emulation、WDG、CRC、EMU 等。优先复用官方实现，不为每项重复封装 MCAL。Flash 提供同步/异步及中断配置接口，FEE 有现成实现；需核对真实忙等待、RAM 执行、读冲突、掉电/寿命及阻塞后选择存储方案，不能因异步 API 即宣称实时安全。
## 4. 勘误驱动的设计审查项
云途芯片勘误 1.8 的目录及相关条目已初读。下列为研发影响判断和待核对项，不等于已实现规避。禁止无授权设备故障注入。
|勘误 ID|项目审查方向|
|---|---|
|E010003、E010002、E010001.A|DMA 与核心/总线时钟关系、通道并发控制及请求源限制；V1 优先评估不使用 DMA 的路径，按负载证据决定|
|E110001、E110002、E110003.A|掉电再上电、欠压和内部电源监测必须落实硬件/软件责任及测试，不能只靠应用状态机|
|E130001|审查时钟分频配置及动态改变策略|
|E300001~004|制动意图 GPIO 的误中断、丢标志及滤波边界；验证信号质量，不能仅依赖边沿事件|
|E403001~004、E405001、E407001~002|通信驱动 FIFO/标志、DMA 和模式适用性；选择真实接口后逐条核对|
|E503001/003/005/009/010|PWM 边界、同步加载、输入捕获与 DMA；真实功率继续禁止；不从例程宣称安全|
|E600004/005/007、E602001、E706001|ADC、比较器和 CRC 相关约束进入使用前审查|
代码中已实际找到 RTC E509001、lpTMR E502001、eTMR E503005 等规避标记，未核对完整行为和所有勘误覆盖；SDK 版本不能替代较新勘误。Arm v4 两项勘误仅适用相应 r0p0 内核及条件，实际内核版本待核。
## 5. 下一步和验收边界
建议先由 BS-MGR 和负责人确认新工程与实施范围，再依据真实 MCU/板 Rev、IDE/编译器/探针版本，选择官方 HelloWorld 配置生成最小 Keil 或真实工具链工程。第一步只验证可复现目标构建、链接/启动及诊断路径，后续独立非功率实测。以实际 MAP、构建日志及版本绑定证据为准。本轮没有执行任何包内程序，没有修改工程、编译、烧录或设备操作；不宣称 Build PASS。正式知识由 BS-MGR 回读整合。
