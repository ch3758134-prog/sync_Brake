# 决定 002：固定分支和全新固件工程落位

依据：负责人明确“分支不应该固定吗”“需要两个固件分支吗”及“改吧，没有什么历史固件工程啊”。正式分支仅 main、management、firmware、app；固件与 App 平行，不合并 main。evidence/bs-fw 是现有专项成果通道，不作为研发分支；无必要不增加其他分支。

firmware 以正常快进提交 ca0abd1eb843c456a21902300b14778286583a3c 清空此前试验工程文件，当前仅 README。父提交 70ffdfbb330fed81fada722a263fe9096c316a91 本身直接继承旧 firmware 6b4c050446e1baa72c50b97c00f2746ffe769f30，因此两个试验提交均保留在唯一正式 firmware 的祖先链中，没有复制或继续使用其代码。旧 firmware-keil-simple 的分支引用仍存在，已废止；连接无删除 ref 能力，需管理员删除。无强推、无新分支、app/main 不改。

专项回执 d770c19e190396822d7b82291ad489d3d7dd8f69 报告已按负责人明确决定制作完整 SDK 基础 Keil 候选；固定 target/keil/BrakeSync.uvprojx、src/、vendor/、docs/。专项按 #6 修订授权落位新 W0 候选自研及可合法公开分发的文件；未经核实 SDK 再分发权，不上传供应商原件，完整本地 SDK 可通过合法原包准备。真实 Keil 构建仍待验，不允许设备操作、实际功率、未授权功能或额外分支。候选 ZIP 不在总管理当前可读范围，不宣称已远端交付。
