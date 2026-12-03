# BrakeSync App 专项研究与工程候选（BS-APP-01）
 
**Worker** BS-APP · **Epoch** 1 · **Issue revision** 2 · **性质**：研究/实现候选，非批准架构、正式 BLE 协议或已验证产品。  
**研发边界**：唯一代码分支 `app`，正式工程预留 `app/`；本次只写入 `evidence/BS-APP/BS-APP-01/`。原有 Flutter/Mock 源码不是新软件资产，不作新项目基线。  
**依据**：#3、#7；management@da0e2f9aaf0d298795d84833a4b27bdc617e91ed 的 AGENTS、SYSTEM、DESIGN、STATUS；历史产品三版路线和获批系统分配；Project-AI-Sys@436900b4c9d016d571db5948020096f4554d8537 的协作、mobile-engineering、project-context 与治理规则。源原件 V1.1/V2.6/V3 的逐页原文在本会话不可直接完整读取；管理 SYSTEM 包含管理方的回读结果，因此下列为已确认摘要 + 可检验候选，不能声称逐页核对。 

## 1. 产品边界和优先交付体验

**已确认**：V1 基础链路验证 → V2 LCD 交付 → V3 App；在 V3 前可以并行研究和准备，不能宣称已交付。App 不是制动实时计算或安全执行节点；断连、退后台、死机不应影响 MCU 独立闭环。重量档与同档制动力微调是两个不同参数。1–10 是历史优先候选，最终枚举/范围取设备能力与正式产品定义，不在 App 写死。  
**V3 用户主线**：打开 App → 扫描附近设备 → 明确设备标识并选择 → 建连与读设备能力/版本/权威快照 → 首页观察设备当前档位、等级、系统状态及故障 → 进入设置更改 → 显示设备受理、生效、保存与重新读回的实际状态 → 退出/断连。  
**首版 App 核心候选**：设备列表与连接管理、设备状态/故障、重量档、档内强弱、配置读写/持久化验证、设备版本。历史增强池（Boost、手动独立制动、停车保持、多配置、OTA、侧摆辅助、响应曲线）**不自动进入范围**。手动制动操作入口默认不提供，待专门安全产品决策。设备固件未提供可靠可用字段时标记“不支持/未提供”，不捏造状态值。  
**首页优先级**：安全/故障及数据是否为新鲜设备数据 > 连接与设备身份 > 当前实际档位及等级 > 设置入口；避免把“手机曾经缓存的档位”当实时已生效配置。 

### 页面和交互

| 页面 | 有效内容 | 关键交互及失败表现 |
|---|---|---|
| 首次进入/设备发现 | 蓝牙状态、所需权限的用途说明、附近广播设备、设备识别信息及扫描状态 | 先解释再请求权限；拒绝可重试；超时/无设备/蓝牙关闭分别显示；不以显示名作为可信唯一身份 |
| 设备连接 | 设备身份、连接进度与失败原因 | 选择设备、取消连接、手动重试、断连后可恢复；前后台切换不伪造在线状态 |
| 首页 | 最近一次**已确认且新鲜**的设备工作状态，档位/等级、故障优先、连接可用性 | 离线显示「已断开」，清楚标明快照已过期；停止显示“正在制动”这类看似实时的旧数据 |
| 参数设置 | 设备报告的当前有效参数、设备支持的可选值、是否存在未保存改动 | 更改形成候选草稿，提交前复核；失败/拒绝/超时展示实际原因；重新读取最终权威值 |
| 故障与状态 | 设备故障代码、设备提供的解释/状态、采集时间、新鲜度 | 不将通信错误等同 ECU 制动故障；未知故障码展示原始值；故障清除不可臆造 |
| 设备信息 | 设备标识、固件/协议版本、功能能力 | 不受支持字段明确隐藏/缺失，不做猜测 |
| 应用设置 | 权限说明、诊断信息导出（未来视隐私决定）、语言等 | 不创建与 ECU 不同步的第二套“设备真值” |

推荐初期导航：**设备/首页**为主入口，**设置**和**故障/详情**为二级页面；连接流程作为一条明确路径。首页不显示底层 UUID、AT 命令、控制循环技术细节。

### 业务状态模型（独立于 ECU 制动状态）

- 蓝牙前提：`unsupported | poweredOff | permissionNeeded | ready`。
- 连接：`idle → scanning → connecting → discovering → identifying → synchronizing → ready`，任意阶段可能转 `failed/disconnected`；`ready` 必须有设备身份、能力兼容性与权威数据快照，不等于底层 GATT 已连。
- 数据可信度：`unknown | fresh | stale | unavailable`；数据附观察时间和设备报告的可用性，时间戳只表示客户端接收时刻，不充当 MCU 测量时间。新鲜度阈值与报告周期是协议及产品待决定项。
- 参数事务：`synced → editing → submitting → accepted → applied → persisted → verified`；`rejected`、`timeout`、`conflict`、`disconnected` 是显式异常路径。**已接受不等于已生效，已生效不等于持久化，收到 BLE 写完成也不等于设备受理**。并非要求 MCU 必须同步回复六条消息；可以通过事务 ID、设备状态读回和可靠保存证据满足语义。
- 设备权威状态保持 MCU 唯一来源；手机缓存仅做提示，断线后禁止发送排队的旧配置命令，重连先读回再允许编辑。
- 设备上不同 HMI 并发变更采用版本戳或修订号进行冲突检测（候选）；重连时刷新冲突而不默默覆盖 LCD 新值。

## 2. 技术栈候选与建议

| 选项 | 适用性 | 成本与风险 | 结论 |
|---|---|---|---|
| Android Kotlin + Jetpack Compose | Android 先行、蓝牙原生 API 精细控制、Windows 本地开发便利 | 将来 iOS 需单独 UI/平台实现；共用协议核心需独立抽取 | Android-only 目标时优先 |
| Flutter + Dart（Android + iOS） | 同一 UI/应用业务逻辑可复用，适合有限页面和 BLE 设备控制 | iOS 构建仍须 macOS/Xcode；BLE 插件维护与后台行为须平台验证；已有试验 Flutter 不算选型理由 | **若 Android/iOS 都在产品目标，建议优先评估这一全新工程方案** |
| React Native + TypeScript | 熟悉 JS/TS 团队可复用语言生态 | 原生 BLE 桥接、包兼容、环境及升级同样需要管理 | 本项目未见特定优势，暂非首选 |
| Android + iOS 双原生 | 极致平台集成、系统 BLE 特性控制精细 | 双代码库成本更高、跨端业务规则需同步验证 | 平台能力有实质差异时采用 |

**当前建议（待共同确认）**：目标 Android/iOS 双端则采用全新 Flutter 工程，以 `presentation`（页面/状态）→ `application`（用例/事务）→ `domain`（设备快照/设置/故障等模型）→ `transport`（BLE 适配）构成轻量职责分界，避免无用抽象层。正式协议编解码独立于 GATT；为此准备无设备的纯单元测试，禁止以假设备页面作为真机成果。若近期仅 Android 且实机验证资源仅 Windows/Android，可 Android Kotlin 先行，但确认跨端策略前不将候选写成正式代码。**本建议不自动批准任何技术栈。**

拟议工程入口（经批准后新建/替换）：`app/pubspec.yaml`, `app/lib/main.dart`, `app/lib/features/device`, `app/lib/features/settings`, `app/lib/features/diagnostics`, `app/lib/core/ble`, `app/lib/core/protocol`, `app/test`, `app/integration_test`。实际技术栈确认后可简化目录，不机械照搬旧 app。  
最小真实交付顺序：生成无旧源码的新工程、真实平台启动/生命周期 → BLE 扫描与候选设备展示（不强制连接真实制动设备）→ 物理 BLE 模块身份及 GATT 发现 → 只读设备身份/状态/版本 → 安全评审后的配置事务 → Android/iOS 真实设备端到端与断链/掉电回读验证。保持分层证据：纯逻辑单测、目标构建、手机设备扫描、BLE 模块通信、MCU 配置接入、整机验证分别记录。

## 3. BLE 合同候选：先确定业务语义，再以器件证据选传输

```text
App UI → App 用例/事务 → 帧编解码 → BLE 传输
                                             ↕
           （BLE 模块：GATT / 串口透明传输机制待证实）
                                             ↕
                 MCU 通信适配与配置/诊断服务
                                             ↕
                   ECU 权威参数/运行状态
```

**禁止据设备未证实规格臆造 UUID、AT 命令、串口速率、消息 MTU、模块认证能力、字节顺序和 CRC。** WLT8016 只是历史候选；须确认实物、板级接口、固件版本、BLE 角色/广播行为、GATT 服务及特征、是否透明 UART、是否多手机连接、配对/鉴权能力。

拟议业务消息类别，不代表已批准线协议：`HELLO/CAPABILITIES`（设备身份、协议版本、可选能力）；`GET_SNAPSHOT`（系统状态、故障、实际重量档/等级、配置版本及数据质量）；`SET_CONFIG`（含请求 ID、预期配置版本、目标字段和值）；`GET_CONFIG`；`GET_FAULTS`；`GET_VERSION`。**禁止写入能实时直接驱动制动功率的远程操作字段**。支持的范围、单位、枚举与错误码由 MCU 统一合同明确；App 不私有映射制动输出值。
 
### 单次设置的端到端时序（候选）

1. App 读取当前设备身份、能力、权威配置及 revision，用户调整本地草稿；显示「尚未提交」，不把草稿渲染为当前已生效。
2. 用户确认后发送 `SET_CONFIG(requestId, expectedRevision, changes)`，传输成功只表示消息送出。
3. MCU 在业务/工况/权限检查后返回受理或拒绝及原因；“在制动中能否改档/改等级”必须由固件系统安全需求决定，不能由 App 自行默认许可。
4. 当 MCU 报告参数已生效后，UI 才可更新“当前生效”。若 MCU 采用延期生效，显示等待而非成功。
5. MCU 保存配置的事务完成后，报告持久化结论。App 再读取设备有效配置及 revision，并核对请求对应的值；重启恢复验证是后期独立系统测试。
6. 断连/超时/重复请求时采用 requestId 去重及快照重新同步（去重保留窗口待固件约定），**不能直接盲重发写命令**。出现冲突时展示设备当前值供用户重新编辑。

### 协议协同问题（交 BS-MGR / BS-FW）

| 依赖 | 需要的输入/共同决定 | 缺失时可独立开展 |
|---|---|---|
| 设备身份 | 永久/会话 ID、配对信任、重置及绑定策略 | UI 和类型化身份模型 |
| 传输 | 真模块型号及手册、角色、GATT、通知、串口透传、MTU、片段与校验 | 不依赖 UUID 的消息边界/编码接口设计 |
| 参数 | 重量档/档内强弱合法范围、修订号、保存/生效条件、运行时变更互锁 | 不写固定数值的状态与设置用例 |
| 状态 | ECU 业务状态、故障表、时效和质量、版本兼容 | 权威快照模型与断连/陈旧渲染测试 |
| 安全 | 配对认证/应用授权、安全重放防护、远程设置许可 | 先只读，安全敏感写入不执行 |
| 并发 | LCD 和 App 同时调整如何冲突解析 | 使用显式版本冲突候选机制 |

## 4. 开发环境、权限与测试路径

- Windows 可进行 Flutter Android 构建/模拟器/真机调试；Flutter iOS 目标构建仍需 macOS + Xcode。Android Kotlin 也优先 Windows + Android Studio + JDK + Android SDK + Android 真机。不能将 Android 模拟器启动视为 BLE 真机连接验证。
- Android 12+ 扫描/连接需要对应 `BLUETOOTH_SCAN` / `BLUETOOTH_CONNECT` 运行权限；旧 Android 版本有不同位置权限规则。权限策略以最低支持版本和实际是否推断位置来确定。
- iOS 使用 Core Bluetooth，声明必要用途并核对实际后台/恢复需求；不要默认 iOS 后台可以无限制持续扫描/连接。当前产品不需要手机后台持续在线维持制动。
- 建议测试矩阵：未授予权限、蓝牙关闭、无设备、相同显示名的多个设备、连接中取消、设备断电、手机后台/杀进程、设备复位、固件版本不匹配、未授权配置请求、设置过程中断开、LCD 并发修改、保存失败、重连快照一致性、未知故障码。每一类的测试结论都要标注 Host、Android 真机、iOS 真机或 ECU 实板层级。
- 若确认为 Android+iOS，分阶段证明 **Flutter 最小真机扫描与 GATT 连接**，再冻结使用的 BLE 库版本；不因试验代码已依赖 Flutter 就复用任何源码。

**外部官方依据（2026-12-03 查阅）**：
- Flutter 跨平台/原生集成：https://docs.flutter.dev/resources/architectural-overview
- Flutter 平台支持：https://docs.flutter.dev/reference/supported-platforms
- Android 蓝牙权限：https://developer.android.com/develop/connectivity/bluetooth/bt-permissions
- Apple Core Bluetooth：https://developer.apple.com/documentation/corebluetooth
- Apple 状态恢复：https://developer.apple.com/documentation/technotes/tn3115-bluetooth-state-restoration-app-relaunch-rules

## 5. 当前可以自主实施与后续授权请求

**本轮能做**：权威需求与原始资料恢复、UI/状态设计、技术栈比较、协议候选、实现任务切分、无设备逻辑试验与报告、专属证据归档和版本回执。

**尚不能做**：删除或替换旧 `app/`，把候选协议固定为 MCU/API 正式协议，改固件、连接真实设备或发布 App。本分支任何既有 Mock 不能计入正式研发资产。 

**向负责人/总管理集中提出的决定**：
1. 产品平台：V3 同时支持 Android+iOS，还是第一阶段 Android 先行？建议目标双端时选全新 Flutter；目标仅 Android 时优先 Kotlin/Compose。
2. 正式代码初始化授权：确认技术栈后，授权在 **现有 app 分支 app/ 目录**以正常前进提交清除旧试验实现、建立全新工程及基础测试；不创建分支、不强推、不合并 main。
3. 联合协议决定：由 BS-MGR 协调 BS-FW，核实蓝牙模块与 MCU 对外参数/状态接口；先批准身份/读取/事务语义，再依据硬件实证冻结线协议。安全敏感写入与设备使用须单独准入。

## 6. 本轮证据与限制

- GitHub 通过连接器读取：#3、#7、管理 docs、固定框架与 `app` 目录树；原 HEAD `5b911b5b57352fb1c8d0017faeb4b00ace078eb0`。
- 技术说明以官方平台文档为基础；其普遍支持不等于具体 BLE 模块兼容。
- 尚未生成/构建正式 App 工程，未进行 Flutter/Kotlin/Android/iOS 目标构建、真机 BLE 测试、设备协议集成或实际制动验证；所有这些状态为 **NOT_RUN**。
- 本文是可供 BS-MGR 回读的专项研究候选；未经共同确认不得直接写为已批准的 SYSTEM/DESIGN 或产品正式协议。
