# 当前研发状态

本轮按实际 GitHub 快照更新。管理体系按负责人最新指令重建，软件研发归零；产品需求、阶段性目标和三版路线已经确定，不重新立项。

| 项目 | 当前状态 |
|---|---|
| 产品需求及版本目标 | 已确定；已回读 V1.1/V2.6/V3 三份原始需求文本，最终细节与最新实体事实仍需核对 |
| 软件工程及自研代码 | Keil 基础工程已在 firmware；基础驱动已实施。App 有研究候选，正式新工程尚未初始化 |
| 软件架构 | 固件/APP 候选已回读；系统总体设计 V0.1 工作稿已形成，重要技术设计待共同决定 |
| MCU/SDK/工具链及 PCB | 用户确认云途 YTM32B1LE0 EVB Q64 Rev.A；固件记录 AC6/SDK 版本，产品 PCB/器件与全部资料仍未核验 |
| 软件编译/测试/实板验证 | W0 用户报告成功构建、烧录和 LED 预期现象；W1 有部分基础外设用户反馈，最新 HEAD 未完整构建/实测验收，App 未运行 |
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
