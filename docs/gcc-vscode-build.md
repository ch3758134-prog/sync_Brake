# VS Code / Arm GNU 构建说明

适用 firmware 分支、YTM32B1LE05 / Cortex-M0+、云途 SDK 1.5.0，基线 647aad31a807ef864c7dfd171bc8bebebc11776c。当前仍运行 LCD 串口验证 main，所有现有 Keil 启用的正式驱动进入编译；不修改 C/H、SDK 原件、Keil 工程及烧录设置。未引用函数由链接器裁剪，不删除源码。

## Windows 安装

- VS Code：https://code.visualstudio.com/
- Arm GNU Toolchain：https://developer.arm.com/tools-and-software/gnu-toolchain （Windows host、AArch32 bare-metal target arm-none-eabi；建议 14.2.Rel1，项目最低 GCC 10；首次实际通过的版本再记录为验证基线）。不要选 aarch64-none-elf 或 Linux target。
- CMake 3.21 或更新：https://cmake.org/download/
- Ninja：https://github.com/ninja-build/ninja/releases
- Python 3.8 或更新：https://www.python.org/downloads/ （镜像校验）

将工具的 bin 或 exe 所在目录加入 Windows 用户 PATH；完全退出再启动 VS Code。不要把本机路径写入仓库。在终端确认 arm-none-eabi-gcc --version、cmake --version、ninja --version、python --version。

## 编译

保留本机 Keil 调试配置，现有 firmware 工作目录增量拉取；有本地修改先检查 git status 和 diff，不强制覆盖。VS Code 打开仓库根目录（有 CMakeLists.txt），安装推荐的 CMake Tools、C/C++ 扩展。

Ctrl+Shift+B 默认 Configure + Build GCC Debug，或在终端：

```powershell
cmake --preset gcc-debug
cmake --build --preset gcc-debug
```

完整重编译：Ctrl+Shift+P -> Tasks: Run Task -> BrakeSync: Rebuild GCC Debug，或 cmake --build --preset gcc-debug --clean-first。
Release：cmake --preset gcc-release 后 cmake --build --preset gcc-release。Debug -Og -g3，Release -Os -g；两者仅构建类型，不代表产品 Release。优化变化影响 GPIO 模拟 SPI、等待循环和实时性，需实测。

输出 build/gcc-debug/output/BrakeSync_Base.elf、.hex、.bin、.map；Release 对应 gcc-release。BIN 起始地址 0x00000000，ELF 带符号，HEX 是烧录候选。compile_commands.json 位于 build/gcc-debug。构建必须完成链接和 Image layout PASS，不烧录报错或旧镜像。链接器输出各 MEMORY region 使用量，size 输出 text/data/bss，二者需综合分析。更换工具链后清理本地 build/gcc-debug 缓存再 Configure，勿清除源码或 Keil 设置。

## 启动与链接

复用 SDK GCC startup.S 与 startup.c，保留 ECC 初始化、SystemInit、DATA/BSS、RAM code、RAM vector relocation，DISABLE_WDOG=1 仍仅 EVB。CPU_YTM32B1LE0 / YTM32B1LE0、Cortex-M0+ Thumb soft-float，-nostartfiles，newlib-nano/nosys 与 libgcc；C11 GNU 扩展、short enum，不启用 LTO。显式清单共 51 个编译单元（50 个 C 文件、1 个 GCC 汇编），与 Keil 已启用清单匹配（仅替换启动汇编）。

原厂 LE05 GCC 链接脚本 __StackTop 指向 m_data 末端 0x20003C00，而 .stack 被放到独立 m_stack，地址不一致。项目复制并修正栈顶为 0x20004000、栈底 0x20003C00，保留 128KB PFlash、16KB SRAM、0xC0 RAM 向量区、1KB heap/stack 默认值。RAM-only 段 NOLOAD，明确 ARM unwind 与 RAM code 子段，增加边界断言。原厂脚本不修改。verify_image.py 检查 HEX 校验和、PFlash 边界、初始 MSP、Thumb 复位向量、RAM 向量及关键链接符号；不是实测。未引用 RAM code 可被 GC，启用 Flash 驱动时需审查 MAP、RAM 函数调用链。

## 烧录与调试

用户已验证 OpenOCD 云途版 2026-10-24 + ST-LINK V2J45S7 SWD 连接、GCC 15.2.1 Windows 构建及 LCD 固件启动；2026-12-09 实板基本点屏与串口控制已确认，见 [LCD 实板验证记录](lcd-evb-bringup-record.md)。当前新增 Windows 编译烧录任务，保留 Keil 工程；暂不新增未经验证的 launch.json。

在仓库根目录执行一次（路径以本机实际安装位置为准）：

```powershell
Set-Content -LiteralPath .vscode/openocd.local.txt -Value 'D:\04_Installers\YunTu\openocd-ytmicro-20261024\openocd' -Encoding ascii
```

本机路径文件已加入 .gitignore；也可设置 YTMICRO_OPENOCD_ROOT 环境变量或将云途版 openocd.exe 加入 PATH（优先级：环境变量、本地文件、PATH）。不需要更换现有 USB 驱动。隔离实际制动功率，确认 3.3V 供电及 SWD 接线，关闭 Keil 或其他占用 ST-LINK 的程序。

Ctrl+Shift+B 仍为仅编译。Ctrl+Shift+P → Tasks: Run Task → BrakeSync: Build and Flash GCC Debug，自动 Configure、重新导出并校验 HEX、OpenOCD program/verify/reset/exit；任何阶段非零退出即中止，不烧录旧镜像。仅擦写 HEX 涉及的 PFlash 区域，不请求整片擦除。

可在 Ctrl+Shift+P → Preferences: Open Keyboard Shortcuts (JSON) 的用户级 keybindings.json 数组中添加以下对象（VS Code 工作区不支持直接分发全局快捷键）：

```json
{
  "key": "ctrl+alt+b",
  "command": "workbench.action.tasks.runTask",
  "args": "BrakeSync: Build and Flash GCC Debug"
}
```

此后 Ctrl+Alt+B 一键编译烧录。脚本使用进程级 ExecutionPolicy Bypass，不修改系统策略。输出需包含 Image layout PASS、OpenOCD Verified OK 和复位结果。负责人已确认更新固件烧录并运行、LCD 点屏与串口控制成功；Ctrl+Alt+B 快捷键本身的完整任务日志未单独回报，在线调试仍待验证。

## 验证状态

前一基线 eef8605 已由 GitHub Actions GCC 13.2.1 及用户 Windows GCC 15.2.1 编译链接、镜像校验通过，旧版 LCD 固件 UART 启动日志已确认。新版本以对应提交 Actions 和实际 Windows 烧录日志为准。RWX LOAD segment 警告仍待单独审查；不屏蔽。LCD 基本实板显示已由负责人确认；完整显示质量及产品验证仍待执行。
