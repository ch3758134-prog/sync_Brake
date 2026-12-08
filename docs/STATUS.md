# 当前研发状态

## 当前管理入口与实物证据（M2 接入）
本项目仍按原已确认 V1→V2→V3 路线开展；不是重新立项。正式目标、工作、成果评价、决定和运行状态见 [统一管理记录](PROJECT_MANAGEMENT.json)，不在本文件复制任务状态。管理迁移以 3cb0542143516d4fcd7df5563a75fb5b22977708 的知识和原 #3–#8 授权为依据，保留历史而不迁移未经验证的通过结论。

- [当前固件工程与说明](https://github.com/ch3758134-prog/sync_Brake/blob/22d9941ea16fb0a3b42ba505db65b0505f25e1a2/README.md)：基础驱动、设备源码及正式 Keil 工程已存在；[专项 seq20 原回执](https://github.com/ch3758134-prog/sync_Brake/blob/102ef30cdecee82a8b298bb4baec889d085dcd5f/evidence/BS-FW/BS-FW-01/status.json) 对应旧 d095462d，不能证明最新完整目标构建/实板验收。
- [当前 App HBuilderX 原生工程](https://github.com/ch3758134-prog/sync_Brake/blob/e004a65c63499177661f41f1f71386837c32df28/app/README.md) 与 [seq8 回执](https://github.com/ch3758134-prog/sync_Brake/blob/e004a65c63499177661f41f1f71386837c32df28/evidence/BS-APP/BS-APP-01/status.json)：迁移已报告完成，结构及纯 TS 检查为专项自报；HBuilderX 真实构建、手机运行和 BLE 尚未确认。
- 系统总体/控制运行/BLE/LAB 候选及器件原件复核均保留在原知识位置；实际重要接口与安全条件未冻结，真实制动功率禁止。当前管理迁移没有执行编译、设备动作、产品验收或增加实施授权。

---

## 迁移前历史状态（下文按原文保留，不代表当前正式工作状态）

本轮按实际 GitHub 快照更新。管理体系按负责人最新指令重建，软件研发归零；产品需求、阶段性目标和三版路线已经确定，不重新立项。

| 项目 | 当前状态 |
|---|---|
| 产品需求及版本目标 | 已确定；已回读 V1.1/V2.6/V3 三份原始需求文本，最终细节与最新实体事实仍需核对 |
| 软件工程及自研代码 | 固件 firmware@22d9941 已建立基础驱动及设备源码；App app@ede036f 已建立 A0/A1 源码；当前均非已完成目标构建/系统验收 |
| 软件架构 | 已有总体、控制运行、BLE/App 及 LAB 离线协议研究工作稿；重要技术设计和正式接口仍待共同决定 |
| MCU/SDK/工具链及 PCB | 用户确认云途 YTM32B1LE0 EVB Q64 Rev.A；固件记录 AC6/SDK 版本，产品 PCB/器件与全部资料仍未核验 |
| 软件编译/测试/实板验证 | W0 有用户报告的构建和 LED 证据，W1 有部分外设反馈；固件最新 HEAD 未全量 Keil 构建/实测，App 结构检查有自报、目标构建及真机未确认；LAB 参考自检不代表两端验证 |
| 真实制动功率 | 禁止，尚未安全准入 |
| V1/V2/V3 | 均未完成；当前目标 V1 |

## 推进方向（不是第二套任务表）
以 [系统总体设计 V0.1](design/SYSTEM_ARCHITECTURE.md) 为跨专业研究工作稿，先统一运行链、控制原理、模块与接口、安全/故障、参数和验证要求。固件独立非功率模块与 App 研究并行；涉及依赖的正式实现先统一合同。V1/V2/V3 发布路线不变。

实际任务及其授权、依赖、回执、状态由 [控制 Issue #3](https://github.com/ch3758134-prog/sync_Brake/issues/3) 和其链接的工作包维护；不在本文件复制任务状态。

## Git 与本轮实际证据
正式分支固定 main、management、firmware、app；firmware 与 app 平行不合并 main。firmware@b19e98442626344341fa5c01fa8e9de91cadea57 已有 Keil、Board、Clock、Reset、GPIO、Interrupt、Timer、Timebase/OSIF、UART、I2C、Watchdog；后两项当前 README 标记尚未真实编译/实测；未见正式 BMA510、BLE、制动 ASW 与调度器实现。证据分支 102ef30cdecee82a8b298bb4baec889d085dcd5f 回执 seq20 早于当前 HEAD；W0 现场记录为专项记录的用户报告，非本轮独立实测。app@9389b6337dda7dd8c617afb002145039ddde0441 有研究回执 seq2，状态 awaiting_decision；目标平台、技术栈及协议尚待决定，不把旧试验代码当资产。详见系统设计工作稿的固定引用。旧 firmware-keil-simple ref 仍存在且废止；evidence/bs-fw 是成果通道，不新增分支。共享连接账号无会话硬隔离。

## 本轮技术研究更新
实际快照 firmware@6f3fc1a296d7cd7f0456d4b2ca5c550089a81a49 已有 BMA510 I2C 设备和 WLT8016 UART 透传设备源码，最新 README 记录两者未启用/未实板验证，正式调度、监督、通信协议、制动控制尚未实现。WLT8016 仅字节透传接口。固件回执仍在 102ef30cdecee82a8b298bb4baec889d085dcd5f seq20，早于最新工程，不验收后续版本。app@c48d49d57e810877c513d875e780500da3017fd7 seq4 报告负责人指示 uni-app/Vue3、基础工程与 UI V0.2 本地候选，Chromium 交互测试自报通过，HBuilderX/真机/BLE NOT_RUN；旧正式 app/ 尚未替换。新增控制和 BLE/App 研究稿，工作稿非正式技术批准。WLT8016 F1_15 Rev2.1 原件未检索到，公开 V1.2 文本仅作参考，图像截图失败。BMA510 原件已定位并查阅相关条目；真实安装/车辆/负载与安全指标仍缺。

## 原始器件资料补齐
负责人新上传 BMA510 Rev1.0 与 WLT8016 F1_15 Rev2.1，均实际读取且哈希已登记。BMA510 p172 安全关键用途限制；WLT8016 p2 删除串口流控、p7 电平兼容待核。旧“Rev2.1 未取得”状态已关闭；实际固件/AT+应用文档/GATT及硬件仍未验证。详见 [原件复核](design/DEVICE_SOURCE_REVIEW.md)。最新 firmware 22d9941，设备驱动文档仍需专项按新版更新，本轮无编译或实测验收。

## 当前工程与离线协议
app@ede036fe8311b2145c37f20bfcdd9d5398484e23 seq6：A0/A1 正式源码按负责人直接确认已落位（c9eeb2d），31文件9页面，结构检查专项报告PASS，npm依赖/构建/真机未通过或未运行，旧Flutter CI待修订；当前固件22d9941，未新增实板证据。LAB协议候选及参考自检已归档，不代表两端实际实现。两份资料补录索引。

## 框架试用接入对齐（负责人已确认）
框架固定引用升级至 Project-AI-Sys@cf3057f9d17fb7ab5ba80dbd06902d516cfb036f，仅引入已研究的规范执行、真实源码审查、负责人直接决定同步、版本证据分离和本地交付衔接；不变更产品代码或实施安全边界。当前固件实际 HEAD `22d9941ea16fb0a3b42ba505db65b0505f25e1a2`，ADC/PWM/Flash/CAN 已有源码及工程引用，完整 Keil 构建/新模块实测尚无证据；最新固件回执仍 seq20，关联 `d095462d4a3dff3e3050256ba12ba02510b4f230`，须专项补齐，#6 W0 授权与后续负责人实际决定待 BS-MGR 收敛。App `ede036fe8311b2145c37f20bfcdd9d5398484e23` 已落位，现有 #7 revision3 继续，未确认目标构建。#8 现有离线协议/总体设计继续，不重复立项。当前优先让全量固件构建、实际模块验证、时序/资源/跨专业接口研究形成可复验的工程证据；总管理按有效需求和用户决定协调，不新增审批。BMA510 仅隔离非功率研究，WLT8016 Rev2.1 约束保留，禁止真实制动功率。此次接入未执行构建/设备动作或确认本机同步，不表示系统验收通过。
