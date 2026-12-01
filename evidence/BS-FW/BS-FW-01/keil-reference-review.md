# BS-FW-01｜Keil 示例审查与自主代码组织原则
## 负责人明确要求
使用 Keil；云途组织代码方式不作为 BrakeSync 模板，只取得必要技术资源，按本项目自身工程原则组织。此要求作为已明确的设计约束；具体目录、启动实现及调度候选仍需按项目权限收敛。不继承旧业务代码。仅研究，不修改产品工程。
## 实际输入与审查
用户上传 Gpio_Interrupt_Demo.zip，842571 bytes，SHA-256 79d79af09ed30bc7f5179b10e4d2391dc2bf66a52b2fd7ba2ed2dd422ec5aa1c。187 条目，ZIP testzip 返回 None。只读解析 uvprojx、链接命令、scatter、启动链、main、历史 build log、MAP；未运行包中 EXE、未编译/烧录。原件和日志不公开上传（含本地用户信息）。
- 工程目标 Device YTM32B1LE05，Cortex-M0+，DFP YTMicro.YTM32B1LE0_DFP 1.4.0；历史构建日志 uVision 5.43.1.0、MDK-Lite 5.43.0.0、ArmClang/Armasm/ArmLink 6.24。历史编译 0 error/0 warning，Code 4040、RO 384、RW 32、ZI 1272 bytes。不能证明当前本地安装或实板功能，更不是新工程构建证据。
- 工程 CPU 配置 PFlash 128KB、DFlash 2KB、SRAM 16KB；CPU 字段 CLOCK 12MHz 不能当实际运行时钟。RegisterFile 指向 MLFT 子型号路径而说明为 EVB Q64，需核实实际封装/器件，不能据此冻结。
- 链接命令实际使用 microlib、strict 和 board/yt_linker.scf；该生成方案 Flash/RAM 向量区域均 192B，栈 1024B，具有 scatter assertions。启动链 RamInit0 → 栈设置 → RamInit1 → SystemInit → RamInit2 → main，存在 SRAM ECC 初始化、数据搬移/清零和 RAM 向量相关逻辑；必须整体理解启动/链接/向量契约。与 SDK 自带启动体系比较后选唯一一致路径，不机械混用或删减。
- uvprojx 所列 platform、CMSIS、rtos/osif 直接依赖文件与 SDK V1.5.0 中同路径文件逐字节对比均一致。生成 board 配置、示例 main 等不作为产品资产。Demo 将 GPIO 测试逻辑、IRQ、Board_Init、业务循环放 main；自动生成 USER CODE 区块，含 UART/DMA 配置和无界自测等待。不能把其目录、初始化策略或自测等待作为产品设计。
## 复用决策与候选边界
|对象|策略|
|---|---|
|芯片头、CMSIS、官方驱动|从已核验 SDK 固定版本按实际依赖复用，保留来源/版权，不重写成熟寄存器逻辑；独立 ThirdParty/YTMicro 或 SDK 路径，内部布局不必为了美观重排|
|启动、向量、ECC、链接|参考真实工程并保留必要语义和依赖，比较官方两套路径，选择完整一致方案；不得为简洁而删 ECC 或 C 初始化|
|Keil 工程|新建产品工程；参考 AC6/DFP、相对路径、链接及 Flash 配置，不复制用户绝对路径、调试会话、生成物；显式设置语言标准、告警、优化及构建产物|
|时钟、引脚、IRQ、DMA 配置|在自有 Board/Config 层依据实物重新建立，只启用实际需要的资源；不沿用 demo 引脚/外设/调试默认配置|
|应用、运行时、设备和服务|全新自研；C、中文专业注释、明确职责和接口；ASW 不依赖 SDK，Runtime 负责初始化和调度；无 USER CODE 生成区、无巨型 main、无无意义包装、无预设空壳|
|YCT|可作研究和配置交叉核验工具，不作为自研代码组织或日常构建的强制依赖；除非另有明确需求|
推荐按 Project/Keil、SDK、Config、BSW/Board、BSW/Driver、BSW/Device、BSW/Service、ASW、Runtime、Tests 的责任逐步成长，不提前造空文件。原厂代码单独标记，ASW/BSW 接口由实际功能推导；Driver 只在需要时提供资源适配、错误处理和时序合同，避免 SDK 一对一重复封装。先取得最小真实构建，再加入有明确使用者的模块。正式目录命名和启动路径为候选，待共同决定。
## 实施准备
Keil 已有真实工程参考和历史构建证据，不再要求用户提供其他通用示例。当前应由 BS-MGR 将本成果纳入工程建立任务，明确新产品分支、路径、实施与验证范围；确认真实板型和当前工具链后开始从零建立最小非功率工程。禁止接入真实制动功率。未执行新工程构建及设备动作。