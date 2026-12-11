# BrakeSync 制动控制研究资料索引

登记日期：2026-12-10。基线 firmware b547dfae4e1ec586acaeeaa3bb47a05d07a2ad69。

本目录管理制动控制研究依据，与 [LCD独立产品研究](../../lcd-standalone-product-study.md)、[I3运动控制研究](../../i3-motion-control-study.md) 相互引用。以下为本轮收到的公开研究资料目录，不等于已将PDF原件上传。当前仓库为 public；未经再分发权限确认，不公开第三方全文或企业试验/标定原件。完整原件在负责人持有的资料包内，待在受控仓库完成二进制归档后逐项核对 SHA-256。本文不含企业内部试验数据。

## 公开资料登记（原件上传待完成）

| ID | 来源及版本 | 原始文件名 | 研究用途 | SHA-256 |
|---|---|---|---|---|
| REF-01 | Elecbrakes EB2 Specifications V2.0, 2026-06-02 | EB_2_Spec_Sheet_3ec305d2b4.pdf | 电气额定、PWM规格 | 1b99d970b95a10c09ae5c34e15659ac695a11887e9dc031537ca0d483e94e226 |
| REF-02 | Elecbrakes EB2 Technical Manual V1.14, 2026-08-03 | EB_2_Technical_Manual_853cb2ded2.pdf | Forward/Reverse/Minimum、方向校准、诊断 | 7b9e3e76e08cae090b1e5db9742a8930a95c716073dd05ee47ea7c1098d35174 |
| REF-03 | Elecbrakes EB2 User Guide, 2026-07-01 | EB_2_User_Guide_dfbbe406fd.pdf | 安装、用户操作与参数 | 0262b3ae683dbac3d2a529a9a32ff49a62b501f3c6ab5801cd0277e7c21e1ce6 |
| REF-04 | Elecbrakes EB2 Wiring Diagram | EB_2_Wiring_Diagram_84c07a509e.pdf | 输入/输出电气边界 | 2f54ab648ef349d6955539a47a5202573adc7049928624a0315b7b32991fe353 |
| REF-05 | Tekonsha P3 Instructions, P/N 5881 Rev C 02/12 | N90195.pdf | Boost、Power、Hold、Reverse、故障诊断 | 5a8ad7e01267909a61c15f4f006574593adf943db7feb7d9f314f4eef80c15f9 |
| REF-06 | 王业，西安理工大学，2023 | 房车同步制动器研制.pdf | 纵向动力学、电磁制动器、坡道、仿真 | 805851d532b27d21df3a6eb1d7845538e1dd4ed5ed74f7ea005ddd6d945d99a6 |
| REF-07 | 马鑫，山东理工大学，2023 | 拖挂式房车电磁制动控制系统研究.pdf | 动力学、制动协调、控制策略 | dbb381bd4c26097c382b3c228827782c1c1373fc394f465b996f2a03da427c86 |
| REF-08 | CN109501787B，授权公告2021-05-25 | 一种全工况的拖挂式房车同步制动控制方法.pdf | 平路/坡道、预制动研究；需区分专利输入和本产品可用信号 | 8924812665490172972b910f228d1c05cdfb86acd3e2b72ebac9e9fd1da4d98a |

其他五份测试记录和工程资料仅登记于受控本地原件资料包，不在公开索引列明企业内部内容。原件共13份，PDF不在本提交中。

## 研究使用原则

- 竞品公开说明书支持行为和接口研究，不意味着公开其内部算法。
- 学术与专利资料的模型、输入假设及适用范围需核查；不默认移植控制策略，专利实施另行评审。
- 测试记录与产品资料是特定对象、工况与配置的证据，不自动成为 BrakeSync 标定值或合格证明。
- 液压执行器与电磁制动器分开建模，不混用压力-电流和电磁制动力数据。
- SIL 参数区分来源实测、公开规格、推导与假设；记录文档ID、页码/表号、单位、条件和适用限制。
- 本次仅登记资料，不修改固件、标定或实际功率许可。

## 公开入口

- [Elecbrakes EB2 Technical Manual](https://d2qmr5ar203tc2.cloudfront.net/EB_2_Technical_Manual_853cb2ded2.pdf)
- [Tekonsha P3 产品页](https://www.tekonsha.com/product/90195_trailer-brake-control-proportional)
