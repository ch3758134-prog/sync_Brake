# BrakeSync firmware development instructions

- 自研 C/H 及 C 测试必须遵守 [编码规范](docs/c-coding-standard.md) 和 [模块设计规范](docs/embedded-module-design.md)。
- 开发前阅读仓库当前管理任务与固定专业研发 Skill；额外执行本分支 [固件编码与审查 Skill](skills/firmware-c-development/SKILL.md)。
- 命名体现模块职责及实际冲突风险；不得机械添加产品名称前缀。头文件保护宏须唯一，遵循编码规范。
- 开发前核对 [固件工程认知基线](docs/firmware-engineering-baseline.md)，从产品需求、接口契约、实现证据和验证计划出发；不以统一命名、包装数量或演示现象代替设计质量。
- 不格式化、重写或擅自升级 `vendor/`；仅修改本次获准范围。Keil 保持简洁的功能分组。
- 提交前执行 `python tools/check_c_style.py`、实际编译及适用测试，检查代码可读性和错误处理。真实 Keil、实板与产品安全验证分别记录。
- 禁止将临时 EVB 诊断或 LED 状态作为实际制动安全许可。没有授权不得进行设备或真实制动功率操作。
- 基础驱动开发阶段优先通过简洁 main 直接调用正式驱动，使用 LED、按键、调试器和仪器观察；未有明确需求不引入自动测试框架或诊断状态机。已废弃的验证模块及其专属测试从当前源码树清除，历史通过 Git 追溯；仍有独立价值的正式模块回归测试放在 tests，不参与固件编译。
- Keil 工程配置保护：日常驱动开发、故障定位、验证程序修改只改必要源码；未经负责人明确同意，不修改 `target/keil/BrakeSync.uvprojx`、调试器选择、Debug/Utilities、Flash Algorithm、烧录工具、接口速度或其他本机调试/烧录设置。若新增/删除源码确需调整工程，先说明必要性并获得授权，最小化修改文件引用及必要 IncludePath，保留其余 XML 原样；提交前核对工程文件 diff。不得覆盖、清除或提交负责人本地 `.uvoptx` 等调试设置。

- GCC 主构建入口：`cmake --preset gcc-debug` 与 `cmake --build --preset gcc-debug`。源码清单变更同步 `target/gcc/sources.cmake`，不得递归扫描 vendor 或引入第二份业务源码。保留 Keil 本机配置；编译、链接、镜像检查、烧录和实测分别记录。

- Git 工作区规范：遵循 [跨平台 Git 检出规范](docs/git-workspace.md)。不要反复对源码执行换行重写；CI 验证 Windows 两种 autocrlf 配置和 Linux 干净检出。诊断用 `python tools/check_git_checkout.py`，不掩盖实际修改、不改全局 Git 配置。
