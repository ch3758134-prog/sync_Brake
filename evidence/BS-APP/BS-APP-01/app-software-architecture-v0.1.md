# App 软件详细架构候选 V0.1
性质：研发设计候选，非正式代码授权或已验证构建。依据管理 32865bc9dbf49cbffe61d00de020a78dde284de0 docs/design/BLE_APP_SYSTEM.md、SYSTEM、DESIGN，及历史 rv_hmi.pdf V4.0 pp17–22、负责人最新 UI 方向。Blue_APP 只参考工程框架。产品名/品牌不从项目代号推定；图片中的电压、温度、DTC、重量范围不是正式数据定义。

## 1 工具链与构建
普通 uni-app Vue3（非 uni-app x），建议官方 Vue3/Vite TypeScript CLI 模板，导入 HBuilderX；不是复制 hello-uniapp。Vue Composition API、Pinia、SCSS、原生 pages.json/tabBar 路由；TypeScript strict、ESLint、Prettier、Vitest 纯逻辑测试，vue-tsc 类型检查（与官方模板实际版本兼容后启用）。Pinia 只作响应式应用状态投影，纯业务不依赖 Vue；不同时使用 Vuex。CLI 包版本、Node、包管理器和 lockfile、HBuilderX 与基座版本待最小构建确认；禁止随意升级或混用不匹配的 DCloud 包。开发机 HBuilderX 可尝试 5.26；未验证。CI 首期 npm ci、lint、typecheck、test、H5 build；App 资源构建不是 APK/IPA，真实原生发行需 HBuilderX/签名。Android/iOS 共源设计，首发平台与 OS 最低版本待确认。
依据：
- https://uniapp.dcloud.net.cn/quickstart-cli.html
- https://uniapp.dcloud.net.cn/tutorial/typescript-subject.html
- https://uniapp.dcloud.net.cn/tutorial/compiler
- https://uniapp.dcloud.net.cn/tutorial/vue3-pinia.html
- https://uniapp.dcloud.net.cn/worktile/CLI.html
- https://uniapp.dcloud.net.cn/collocation/pages
- https://uniapp.dcloud.net.cn/collocation/App.html
- https://uniapp.dcloud.net.cn/api/system/ble.html
- https://developer.android.com/develop/connectivity/bluetooth/bt-permissions
- https://developer.apple.com/documentation/corebluetooth
- https://vitest.dev/guide/

## 2 模块与依赖
app/（CLI根）: package.json、package-lock.json、vite.config.ts、tsconfig.json、README.md、src/{main.ts,App.vue,manifest.json,pages.json,uni.scss,pages/,components/,composables/,domain/,application/,stores/,infrastructure/,i18n/,static/}、tests/{unit/,integration/,fixtures/}。四个一级页面 home/config/status/settings；次级 device/scan、setup/index、config/weight、diagnostic/detail、device/info；高级调节与多配置按产品能力后续实现，不预建空模块。首次设置一个独立路由含分步状态，不把全部 App 写入一个 SFC。共享组件如 BrakeLevelControl、StatusBanner、SettingRow，原生 TabBar，统一主题变量，页面不重复业务逻辑。用户文字集中管理，后续中英、单位切换；品牌/产品名待确认。避免在业务层依赖 UI、uni、Pinia。Application 通过领域/应用端口使用 DeviceGateway（连接、识别、读取、请求、事务更新）；Infrastructure 实现端口，协议 codec 独立于 BLE transport；应用启动处单一组合入口注入 gateway，非通用 DI 框架。页面/composable 读取 Pinia 投影及发起应用命令；应用服务唯一推进事务和会话，Pinia 不复制配置规则；领域为独立纯函数与类型。Mock gateway 只在测试/开发入口显式注入，正式构建不得回退模拟状态，默认未连接。
建议早期文件（按需创建）：domain/device.ts、domain/config.ts、domain/session.ts、domain/configTransaction.ts；application/ports/deviceGateway.ts、application/deviceSession.ts、application/configurationService.ts；stores/device.ts；infrastructure/mock/mockDeviceGateway.ts（开发限定）；以后 infrastructure/ble/uniBleTransport.ts、infrastructure/protocol/codec.ts、infrastructure/device/bleDeviceGateway.ts、infrastructure/storage/preferences.ts。避免一文件一类空架子、通用事件总线、无职责 wrapper、直接在页面调用 uni BLE。
命名准确英文、中文注释解释契约/异常/原因；SFC script setup lang=ts，组件只 props/emits；可复用业务逻辑放纯 TS；strict 下边界接收 unknown 并运行时校验，不能通过 as 断言接受外部报文；不使用 any 逃逸。重要分支具可测试确定性。依赖锁定、无无关原生权限、无账号云端/后台常驻默认功能。

## 3 状态与设备真值
独立维度：AdapterAvailability（unsupported/permissionDenied/off/available）；Session（idle/scanning/connecting/discovering/identifying/synchronizing/ready/disconnecting/error）；DataQuality（unknown/fresh/stale/unavailable）；ECU 实际工作状态独立来自确认快照，未知枚举保留未知；授权/能力/兼容独立于已连接。Domain 类型候选 DeviceIdentity、Capabilities、ConfigSnapshot、SystemSnapshot、FaultSnapshot、ConfigDraft、ConfigRequest、ConfigResult。快照带身份、会话 generation、配置/快照版本、有效性与接收时间；不把接收时间冒充测量时间，时效阈值待合同；客户端本地唯一会话标识不等于协议字段。异步回调按 generation 丢弃旧会话；切换设备立即清空旧快照。连接后同步新鲜数据才显示实时值，能否配置由授权、能力、当前数据和事务状态决定；最终许可 MCU 判定。离线不显示伪正常、旧实时值或可操作加减；可单独标注上次数据（首期不必）。故障与通信失效不同；未知故障不能冒充正常。
配置：weightGearId 与 strengthLevel 独立。合法范围/档位由设备能力和批准合同；1–10 与示例重量不写死。前端只检查合法候选；MCU 最终原子校验、互锁和生效。初次流程连接并同步 -> 选重量档 -> 选强弱 -> 确认请求 -> 实际结果；返回首页只有权威结果。首页加减即时显示待确认目标（明确与当前生效值分开），不直接修改已确认快照。建议每设备单个在途配置事务，按钮等待期间禁用，避免重复请求和并发写。事务阶段 accepted、applied、persisted、verified 各独立证据；拒绝/版本冲突/超时/断连/保存失败/回读不一致可分别呈现。请求ID与预期版本属合同候选，非线协议；冲突刷新再确认，超时和断连转结果未知，禁止盲重发；重连读取真实身份/能力/配置/状态/可用事务结果，不能由相同值推定上次请求一定完成。若实际生效但保存失败，显示已生效、未保存；回读须覆盖实际所需语义。跨 LCD 修改只更新权威快照，草稿冲突提示，不静默覆盖。

## 4 平台、通信和生命周期
App.vue onLaunch 初始化一次服务、onShow 恢复前台并验证当前会话/刷新、onHide 停止前台扫描及不必要定时器，数据时效重新评估；不依赖手机持续后台运行。页面 onShow 订阅视图状态，onHide/onUnload 清除页面专属资源，不因切换 Tab 重建全局 BLE 连接或重复注册监听。适配器关闭/权限拒绝/系统杀进程有明确恢复入口。Android 12+ 扫描/连接运行时权限，旧平台定位条件按实际支持版本核对；iOS Bluetooth 用途描述及后台限制，初期仅前台业务。H5 是界面验证平台，不作为 DCloud App BLE 真机证据。BLE 通用传输 API 只处理扫描连接发现订阅收发关闭、错误和取消；不处理制动业务；单会话，串行写及有界队列/分包重组，实际 GATT、MTU、写模式、订阅时序与模块事实和双端协议一致后才实现。官方 DCloud 文档提示平台差异，不能复制 Blue_APP 的 UUID/MTU/重试或固定密钥。设备身份不能以广播名替代。实际配置写入需认证授权与隔离测试准入，无直接制动命令。无真实 BLE/协议实现本轮。

## 5 实施与验收
A0 官方 CLI 工程锁定工具版本，最小页面、H5 与 Android 基座实构建；保留 HBuilderX，iOS 按可用环境验证；旧 Flutter CI 另授权清理。
A1 独立路由、共享组件、样式、i18n 字符串和无设备状态；页面支持安全区域与可读性，默认不显示未启用选配。
A2 纯 TS 模型、单一应用状态、显式 Mock gateway 与 session/配置事务、首次流程；单元测试和页面组合测试。Mock 正常、已连未同步、拒绝、保存失败、断连、重连、冲突等确定场景，不混入发布路径。
A3 实际 BLE 适配（先授权的非功率字节验证）、协议 codec 及跨端测试向量；模块资料/共同合同决定后开始。
A4 MCU 只读集成，随后另行获准受控配置；真实 Android/iOS 设备、异常、跨 LCD 并发、掉电、兼容性验证。
单测：独立重量/强弱、未知范围拒绝、能力禁用、快照过期、跨设备旧回调、重复提交、拒绝不改快照、受理不等于生效、生效但保存失败、回读不匹配、版本冲突、断线不重发、重连只读同步。集成：跨四页共享状态、首次设置取消、后台恢复、权限被撤回、真实连接通知与断连、日志不含敏感信息。分别记录 typecheck/lint/unit/H5 build/App build/真机/实物联调，任何一项不能替代后项。当前为设计研究，全部本轮构建和测试 NOT_RUN。

## 6 当前待决
负责人已要求按 uni-app 开发，管理亦采纳为研究方向；本轮建议 TS/CLI/Pinia/Vitest 和目录边界为专项候选，具体版本必须实构建验证。正式 app/ 初始化、旧 Flutter CI 处置仍待 #7 扩权；本轮不更改正式代码、工作流或其他分支。目标平台首发范围、正式品牌、功能选配与设备合同待共同决定，不阻塞 UI/纯逻辑研究。
