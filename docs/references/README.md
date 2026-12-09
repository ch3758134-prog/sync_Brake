# BrakeSync 原始技术资料管理

原始资料是工程配置项，与 SDK、源码和验证记录独立管理。保留厂家原文件及版本，不用二次整理替代原件。当前仓库为 public，厂家 EVB 手册有 Confidential 标注；原始文件集中打包给负责人用于私有 GitHub 资料仓库（或现仓库改为私有后导入）。公开仓库仅记录资料目录、版本、原件 SHA-256 和适用范围。**以下索引不是 PDF 已入库声明**；实际原件上传需负责人本地 Git 导入。不得把 Rev.C 原理图当作 Rev.A 实板原理图使用。

| 相对归档路径（docs/references/ 下） | 版本/适用范围 | SHA-256 |
|---|---|---|
| lcd/HD26675T-1 Model (1).pdf | 12864-05D 2026-11-17 | `045347e22914f461a64e81eea2ccab5d1384d13da1c039024e7e975045bf1f39` |
| lcd/ST7565R.pdf | Ver.1.7c | `16b0829ff1a510cef91b81a02f96659b96e86386a86f753a3af0f7dc88a33b16` |
| mcu/YTM32B1LE0-EVB-LQFP64评估板参考手册.pdf | Rev.A V1.0，Confidential | `bfd1af667d38b3fb2f73d469150af3162a877b604a1503fcaa0679616b432c04` |
| mcu/YTM32B1LE0x数据手册_v2.0.pdf | v2.0 | `c8e78ce4d47c2329aca7b310a3c76023dd369a03545d68966bdb2a31266762fa` |
| mcu/SCH_YTM32B1LE0_EVB_Q64_RevC.pdf | Rev.C，仅参考 | `65c9198ac5f31b2f58efb6e8af4205fafb92c7277ed54b68f6063969264f41c6` |
| sensors/BST-BMA510-DS000-03.PDF | DS000-03 | `0eb1c96383b37a31604ad75ea4e389a96390c31426b783915268fe1d8a1e8099` |
| bluetooth/WLT8016模块规格书_F1_15_Rev2.1.pdf | Rev2.1，原件此次未检索到 | 待补录 |

工程参考：ST7565R p.26–27、41 定义显示 RAM 和起始行；HD26675T 图纸定义实际128×64像素和独立 RGB 共阳背光；Rev.A EVB 手册印刷页4、9–12定义供电、引出接口；原厂资料版本不等于本项目硬件版本。

新增资料须按器件/板型归类、保留原始版本、登记 SHA-256，旧版本不直接覆盖；设计与实测记录链接至适用资料。仅在具有发布权限的仓库保存原件。原始照片同样按验证日期归档，不用照片推定未测项目。
