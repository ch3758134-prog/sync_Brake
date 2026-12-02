# SDK V1.5.0 固件资源纳入范围

原件 SHA-256：`07fc1595f0cbb63b6ed78b252d82aa6c337779eaffc478c2cebdf401f135a292`。

纳入 876 个原始文件（874 个原路径存储、2 个无损 XZ 归档）：YTM32Bx_SDK 根 LICENSE.md、完整 CMSIS Core/DSP、platform（下述例外）、rtos/osif；原字节保持不变。云途根许可允许条件性再分发；CMSIS Core/DSP 源码含 Apache-2.0，两个 ComputeLibrary 文件含 MIT 原文；附 Apache-2.0 正文，保留原版权、许可声明。无 SPDX 的同包平台资源按根许可证处理；未将全部 SDK ZIP 视为单一许可证。另加 SDK 哈希清单及 Git 行尾保护。

未纳入：明确带 Yuntu Confidential 条款的 Green Hills 链接文件；SDK 配置工具 `sdk_cfg/`（含嵌套 Git 元数据、第三方 JS 等）、其工具元数据 `sdk.json`、YCT_Demos（非固件构建依赖）。上述资源继续由负责人合法本地保存，不公开提交。

本次直接上传的接口无法传输两个约 5 MB 的原始单文件：YTM32B1LE0.svd 与 arm_common_tables.c，改用无损 XZ 存储并保留原始 SHA-256；需要时运行 `python target/keil/restore_optional_sdk.py` 恢复。SVD 仅为工程浏览项目，非编译依赖，已从 Keil 工程树移除；自定义 SVD 未启用。DSP 公共查找表不在当前工程引用中。所有剩余 Keil 工程引用、包含目录及 scatter 路径均满足；不修改自研源码、启动及链接配置、编译属性。静态检查不等同于 AC6 构建，真实 Keil AC6 汇编/链接、烧录及实板验证均 NOT_RUN。
