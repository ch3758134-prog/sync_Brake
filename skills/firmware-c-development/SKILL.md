---
name: firmware-c-development
description: BrakeSync 自研 C 语言模块设计、编码与逐文件质量审查。适用于所有本项目固件代码修改。
---
# 固件编码与审查

1. 先读取当前任务、HEAD、已有实现及项目的 `docs/c-coding-standard.md`、`docs/embedded-module-design.md`。核对模块责任、接口、硬件依据及调用上下文；不以代码数量代替完成度。阅读 `docs/firmware-engineering-baseline.md`，从需求与事实出发判断是否需要抽象、修改或测试；未证实的硬件行为留作验证项。
2. 编写实际代码时统一 Allman、4 空格、独立声明、逻辑空行、英文语义命名和必要中文注释。公开接口契约集中在头文件；状态所有权、勘误、临界区、失败路径须清晰。头文件保护宏按模块职责和实际冲突风险命名；通用模块不机械添加产品前缀。第三方 SDK 不重排。
3. 逐文件阅读，检查复杂函数、隐式依赖、返回值、初始化、超时和异常；涉及 ISR 检查所有权及临界区。失败不能伪装成成功。未明确的安全策略不自行冻结。
4. 运行 `python tools/check_c_style.py`，再执行适用构建和测试；自动格式检查只是最低门槛，不代替可维护性审查。记录真实证据与未运行项。交付前检查 Keil 引用、Git 差异和远端 HEAD，明确是否可拉取及测试。

## Keil 工程配置保护

Keil 工程配置保护：日常驱动开发、故障定位、验证程序修改只改必要源码；未经负责人明确同意，不修改 `target/keil/BrakeSync.uvprojx`、调试器选择、Debug/Utilities、Flash Algorithm、烧录工具、接口速度或其他本机调试/烧录设置。若新增/删除源码确需调整工程，先说明必要性并获得授权，最小化修改文件引用及必要 IncludePath，保留其余 XML 原样；提交前核对工程文件 diff。不得覆盖、清除或提交负责人本地 `.uvoptx` 等调试设置。
