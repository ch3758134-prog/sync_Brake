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

本轮仅迁移构建，不自动烧录、不新增未经验证的 launch.json，不猜测 ST-LINK 对云途 OpenOCD 的支持。保留原 Keil 下载方案；后续确认现有探针及 Flash 工具能否加载外部 HEX，再配置 VS Code 下载/在线调试。不能假定 Keil F8 会下载 GCC 文件。首轮先隔离功率验证复位、UART1、蓝灯周期、LCD。

## 验证状态

容器无法解析 GitHub，且无 arm-none-eabi-gcc；本地完整 GCC 构建未执行。仓库 Actions 构建如有权限将运行；结果以对应提交日志为准。即使 GCC 构建通过，实际烧录、运行和产品验证仍待执行。
