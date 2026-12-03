# App UI V0.2.0 原型
## 来源与范围
负责人要求先寻找历史 App 研究，基于既有方案实际做页面。个人资料库恢复 RV_Brake_App_Analysis_Client_Solution.pdf、rv_hmi.pdf（V4.0 第17–22页）及较早版本 HMI 资料；管理 SYSTEM.md、DESIGN.md、design/SYSTEM_ARCHITECTURE.md 核对：重量档和档内制动力独立，历史区间与1–10示例不是正式标定，控制器权威，失联不是制动故障，选配非默认。Blue_APP 仅参考基础框架。原始资料不上传。
## 实现与交付
本对话附件 BrakeSync-UI-preview.html、BrakeSync-UI-uniapp.zip、BrakeSync-UI-home.png。单路由 Vue 3 SFC 视图原型，共享纯 JS 演示状态模型；HTML 预览为独立渲染实现，内联相同模型。四栏首页/配置/状态/设置，重量档选择与确认、首次设置三步、正常/离线/故障详情、设备信息、高级选配预览。选配默认关闭；离线隐藏数值并禁止调节；顶部恒显未连接真实设备。无 BLE、无实际制动、无持久化、无真实状态确认；高级参数不实现写入。颜色、图标、布局、示例数据均为临时设计，未冻结品牌或正式页面路由。
## 验证
Node JS语法、JSON解析、ZIP完整性通过。Chromium 390×844 页面测试通过：增加制动力、重量档确认且力级保持、离线隐藏值及禁用操作、故障详情、首次设置流程、选配配置新建；无 JS page error。初次 file:// 导航受运行环境策略阻止，改用 set_content 测试 HTML 完整内容。非 uni-app 编译结果；HBuilderX、Android/iOS 真机均未执行。
## 管理边界
#7 revision2 仅允许 Markdown/JSON 成果写入，原型源码及预览作为会话附件交付，未写入正式 app/，未改 CI 或其他分支。建议总管理确认技术栈和正式目录落位授权后，再将审定 UI 纳入工程。无需重启既有 HMI 研究。
