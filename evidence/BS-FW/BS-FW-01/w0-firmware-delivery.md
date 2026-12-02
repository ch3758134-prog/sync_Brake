# BS-FW-01｜W0 正式 firmware 落位交付
## 本轮授权与结果
#6 revision 3 / epoch 1；management@da0e2f9aaf0d298795d84833a4b27bdc617e91ed，firmware 原起点 ca0abd1eb843c456a21902300b14778286583a3c。按总管理直接执行通知完成唯一固件分支落位，未创建分支、未合并或发布。真实目标 commit [ff7eb49cb80531fe28e3d019f6c83871c7fe81b4](https://github.com/ch3758134-prog/sync_Brake/commit/ff7eb49cb80531fe28e3d019f6c83871c7fe81b4)，父提交 ca0abd1eb843c456a21902300b14778286583a3c，非强制预期 HEAD 更新后已回读。工程入口 [target/keil/BrakeSync.uvprojx](https://github.com/ch3758134-prog/sync_Brake/blob/ff7eb49cb80531fe28e3d019f6c83871c7fe81b4/target/keil/BrakeSync.uvprojx)。
原用户候选 BrakeSync_Base_Keil.zip（5449588 bytes，SHA-256 287bcd0ba7b25c17e057bacca199581b6abd7325ab130f1463242df7723aae5a）重新读取、CRC/hash 一致。候选三个自研 C/H 和 77759 bytes uvprojx 原样落位；新增本地 SDK 导入、README、验证记录、忽略配置，无其他功能。正式分支树恰有 8 个文件，已逐项匹配本轮本地实施文件的 Git blob SHA：
- .gitignore：5ae7c9d188985d724312cc18768dfea208e4646a
- README.md：f73d2c2780a133812ffcf4b598ab7fc2633938dc
- docs/w0-verification.md：c6ea141708c4cea7ce1e2d04ca551c574260e5f2
- src/bsw/board/board_info.c：086b0a30fcd032d63ae4d9e812b20886ac36ba14
- src/bsw/board/board_info.h：42aaa0aced1ed3342f810174fac370a07196e72d
- src/main.c：be041232f468093944ed761d91f297bc82b074f4
- target/keil/BrakeSync.uvprojx：cf92862d886b10d30c7768f00cdce806556fd1a6
- target/keil/import_sdk.py：054a21327347e904e397a93ca56f0343b78fd9c9
## 依赖、许可和真实验证
- 原始 SDK 1.5.0 ZIP（5407125 bytes，SHA-256 07fc1595f0cbb63b6ed78b252d82aa6c337779eaffc478c2cebdf401f135a292）来自用户从云途下载的合法原件。根 LICENSE.md BSD 三条款、CMSIS Core 示例 Apache-2.0；全包逐组件再分发许可尚未完全核定。依 #6 选择本地导入，不公开提交任何原厂文件/PDF。用户可继续使用原完整候选包或原始 SDK，合法入口 https://account.ytmicro.com/ 。本地 vendor/ 由 Git 忽略；不是裁剪 SDK。
- 新 target/keil/import_sdk.py 实际在干净隔离目录执行：首次完整导入、1229 文件逐字节对照、重复导入只校验、错误 ZIP 拒绝、修改过的现有 SDK 拒绝覆盖均通过。原始 ZIP 核验后解包，不执行厂商程序。Windows 本机尚未验证。
- 新导入目录 XML 核对 32 组、168 文件引用、31 条 C include path 与配套 scatter 全部存在，默认 7 C + 1 asm、58 C/asm 排除。XML 与候选 blob 完全相同。7 个 C 单元 LLVM Clang 17 ARM-target freestanding C11 实际编译均 exit 0、无诊断、产生 ELF 对象；模拟 __ARMCC_VERSION，不是 AC6。真实 uVision 分组解析、AC6 汇编/链接/MAP/Target Build、烧录/运行/实板、MISRA、安全验证均 NOT_RUN。
- 未增加外设初始化/调度/功率；看门狗关闭仍仅 W0 非功率例外，不推广。实际板型及工具链仍待核。
完整命令及证据 [docs/w0-verification.md](https://github.com/ch3758134-prog/sync_Brake/blob/ff7eb49cb80531fe28e3d019f6c83871c7fe81b4/docs/w0-verification.md)；本地 [README](https://github.com/ch3758134-prog/sync_Brake/blob/ff7eb49cb80531fe28e3d019f6c83871c7fe81b4/README.md)。
## 下一步
BS-MGR 独立验收本次提交和证据并组织本地 Keil build-only。用户在本地 Git 工程切换 firmware（不强制覆盖修改），python target/keil/import_sdk.py <原始ZIP路径>，打开 target/keil/BrakeSync.uvprojx，Rebuild only，记录 SHA/工具版本/日志/AXF/HEX/MAP。禁止设备连接、烧录和实际制动功率。后续驱动和正式运行架构按另行授权推进。main、app、management 和退出研发的 firmware-keil-simple ref 均保持原 SHA；仅 firmware 和授权 evidence/bs-fw 发生变化。此回执为专项提交，不是管理验收或产品发布。