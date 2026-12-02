# BrakeSync firmware

唯一正式 MCU 固件开发分支。Keil 工程固定在 `target/keil/BrakeSync.uvprojx`，源代码在 `src/`，官方 SDK 资源在 `vendor/`（按合法授权管理）。

本提交仅清空此前试验代码、建立干净研发起点；未放入任何新代码、SDK 或 Keil 工程。下一项工作按 [Issue #6](https://github.com/ch3758134-prog/sync_Brake/issues/6) 同步新建的基础工程候选，严禁真实制动功率输出。管理入口见 [management/AGENTS.md](https://github.com/ch3758134-prog/sync_Brake/blob/management/AGENTS.md)。不再创建其他长期固件分支。
