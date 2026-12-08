# BrakeSync 研发入口

## 当前生效：M2 统一项目管理（本轮负责人要求接入）
- 固定框架：[Project-AI-Sys V0.9 M2](https://github.com/ch3758134-prog/Project-AI-Sys/tree/fab25f327148c3b60de6461f8c37b5679ece97ad)；[M2 业务合同](https://github.com/ch3758134-prog/Project-AI-Sys/blob/fab25f327148c3b60de6461f8c37b5679ece97ad/project/design/MANAGEMENT_SYSTEM_M2.md)。
- 正式管理权威：[docs/PROJECT_MANAGEMENT.json](docs/PROJECT_MANAGEMENT.json)；内容与原件关系：[docs/PROJECT_STRUCTURE.json](docs/PROJECT_STRUCTURE.json)。先读实际最新管理记录、SYSTEM、DESIGN、STATUS、专项原件及既有授权。目标/正式工作状态/成果检查/决定只维护 M2，不再根据 Issue 开闭或旧 status 字段判断正式状态。
- 原 #3 控制入口与 #4–#8 任务保留既有责任、实际授权原文、epoch/revision、讨论和证据；原 #1/#2 保留历史。M2 记录中的授权范围不得超出原有效决定。所有专项按固定成果通道提交版本与回执；总管理统一追加正式管理事件，避免多个 AI 会话同时覆盖同一管理文件；先核对 blob SHA，按预期版本提交并回读，不改历史前缀。专项不能自行接受成果或冒充负责人。普通研究与已授权实施继续，不要求重新立项或逐步审批。
- 本轮是管理组织迁移，不是新技术方案批准、任务验收、实际设备操作或实施扩权。旧框架引用、状态及通知属于历史依据；与 M2 管理方法冲突时以本段为准，原产品、专业规范、工程及安全限制继续有效。真实制动功率禁止。


- 正式管理：ch3758134-prog/sync_Brake / management；本分支是唯一当前管理入口。
- 框架：见上方 M2 固定 commit，不自动升级。
- 知识入口：[docs/INDEX.md](docs/INDEX.md)；[当前状态](docs/STATUS.md)。
- 管理控制：[Issue #3](https://github.com/ch3758134-prog/sync_Brake/issues/3)；现任总管理 BS-MGR，epoch 1。
- 项目领域：embedded、automotive electronics、system design、mobile。
- 工程：固定四条正式分支：main（入口）、management（管理）、firmware（唯一 MCU 固件）、app（唯一手机 App）。firmware 与 app 平行，不合并 main。Keil 工程固定 firmware:target/keil/BrakeSync.uvprojx。此前试验代码不作为资产；多余 firmware-keil-simple 已退出研发，待管理员删除其 ref。evidence/bs-fw 仅为授权成果通道，非产品分支；不随意增设长期分支。
- 当前授权：总管理可维护管理知识和组织任务；专项必须按当前 Issue 的范围工作。未经具体授权不修改产品代码，不合并/发布，不执行设备动作。EVB_NO_BRAKE_POWER；真实制动功率独立安全准入前严禁操作。公开仓库不上传受限资料。
- 旧 ProjectControl、P0–P8 管理流程、旧任务授权全部退出；历史有效产品决定、安全和工程质量要求保留。

开始任务先读固定框架 AGENTS、core、相关 Skill、本项目 INDEX、控制 Issue 和任务。以实际证据区分事实、要求、设计、实现、验证。重要技术设计与负责人共同决定，普通可逆研究/管理判断主动推进。不得把旧源码当新项目资产或以管理文件数量当成果。写入前核对授权及 HEAD；正式发布由人确认。

负责人已同意试用新版框架。BS-MGR 保持总管理，BS-FW 为持续固件专业责任；正式专项须先具备明确的直接成果通道，专项按 Issue 授权写专属路径和回执，总管理主动回读、验收及整合。参照固定框架 orchestration/COLLABORATION.md；不得将候选成果当正式设计。普通 Issue 评论写入未证实，优先 Git 成果分支。试用不改变产品需求、安全、代码实施授权及历史软件归零原则。

## 历史框架试用对齐（保留原授权与决定依据）
负责人在框架系统审查对话中明确同意按审查方案继续试用：采用上述固定候选框架，保留 BS-MGR、BS-FW、BS-APP 身份、原产品需求、工程分支、项目编码规范、全部安全与既有实施边界。本次仅升级研发方法和协调入口，不代替 BS-MGR 对现有任务的验收、授权修订或产品技术决定。当前所有活动任务共同使用此入口的框架 ref；旧任务及历史回执中的旧 ref 保留为历史依据，不因此扩大权限。下次运行先读取本入口及 #3 和本专项当前 Issue，复核实际工程、有效规范、依赖、回执与受测版本；BS-MGR 收敛实际范围与记录，专项按实际获准范围开展工作。交付优先指引已安装本地工作台获取/检查更新/同步/打开实际工程，不重复发 ZIP；本机状态未知时如实说明。
