# Windows / Linux Git 工作区一致性

## 仓库约定

固件唯一分支为 firmware。自研 src/tests C/H 必须为 UTF-8 无 BOM、LF。
.gitattributes 固定 text/eol，并禁用额外 clean/smudge、ident、编码转换；
.editorconfig 与 VS Code 默认设置保持 LF。原厂 SDK 的 -text 规则保留，
不批量格式化 SDK、不改变任何已有 SDK blob。

CI 在 Linux 构建前检查实际检出字节，另以两个 Windows runner 分别在
core.autocrlf=true/false 下检出，检查实际属性、HEAD/Index/工作区字节、
Git clean hash、受管状态及 C/H 风格。检查脚本只读，不修复、不暂存、不提交。

## 正常开发

正常增量更新仍然使用 git pull --ff-only origin firmware。
无需每次设置 Git 或执行额外修复；新建 Windows 克隆推荐一次性设置本地选项：

```bash
git clone -c core.autocrlf=false --branch firmware --single-branch https://github.com/ch3758134-prog/sync_Brake.git BrakeSync
```

在干净检出中，如有必要运行：

```bash
python tools/check_git_checkout.py
python tools/check_c_style.py
```

第一条是干净检出的诊断工具，不是有意修改源码时的通用提交门槛。
日常开发仍使用代码风格检查、差异审查和构建测试。

## 已有旧工作区异常

历史 Windows 工作区曾出现 47 个 C/H 文件原始字节与 HEAD 和 Index 一致、
但 Git 状态仍报告修改。该现象不能仅凭字节一致确定根因。
仓库规则不能直接修复既有本地 index 或高优先级 .git/info/attributes。

首先保护真实修改与未跟踪文件，检查 git diff --raw、git diff --summary、
git config --show-origin、git check-attr、Git clean hash。不要使用 reset --hard、
assume-unchanged 或 skip-worktree 掩盖问题。确认没有真实修改后才允许
按准确文件列表重新登记索引；仍异常时采用独立干净克隆作为研发工作区，
保留旧目录及其本地 OpenOCD/Keil 配置，不自动复制旧 build、index 或缓存。
新工作区由已有配置生成并校验新固件，不烧录旧镜像。

本治理变更不修改固件 C/H、SDK、Keil 工程、硬件参数或烧录配置。
Windows CI 可证明干净检出的行为，不能替代负责人电脑上的既有工作区诊断。
