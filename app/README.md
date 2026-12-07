# 拖挂制动器 App — A0/A1

使用 HBuilderX 原生 uni-app Vue 3 工程（不是 uni-app x，也不是 CLI 项目）。
研发代号 BrakeSync 仅用于代码仓库，客户品牌尚未确定。

## 日常运行

1. 同步 GitHub 的 app 分支。
2. HBuilderX 导入本目录（直接包含 manifest.json、pages.json、App.vue、main.js）。
3. 运行到内置浏览器检查页面，或运行到 Android 手机/模拟器的标准运行基座。优先沿用现有 HBuilderX 5.26 App 开发版和匹配基座。
4. 若 HBuilderX 提示 AppID 缺失，使用独立测试 AppID，不复用 Blue_APP 的身份；不要上传签名文件、账号或密钥。

无需执行 npm install，无需安装 Vue、Pinia、Vite、Sass、TypeScript 或 Vitest 软件包。Vue 3、Pinia、TS/SCSS 编译使用 HBuilderX 内置能力。package.json 仅保留无依赖的研发检查入口，不负责 App 构建。

## 工程分层

App.vue / main.js / manifest.json / pages.json / uni.scss：应用基础配置。
pages/：首页、配置、状态、设置及五个次级页面。
components/：共享界面组件；stores/：Pinia 设备状态投影；domain/：纯 TypeScript 模型；i18n/、styles/：公共文字及样式。
本阶段无真实设备、无 BLE、无实际参数写入；默认未连接，禁用相关操作。

## 研发检查（非用户日常运行前置）

有 Node.js 22 的研发环境可直接运行 npm run check:structure 和 npm test，无需 npm install。
前者检查项目根、路由、配置及离线默认值，后者运行纯领域模型用例。
GitHub CI 仅运行结构检查，不能替代 HBuilderX 编译或真机运行。HBuilderX 实际编译、目标平台兼容性、AppID 和发行身份仍需验证。
官方依据：https://uniapp.dcloud.net.cn/quickstart-hx 、https://uniapp.dcloud.net.cn/tutorial/compiler.html 、https://uniapp.dcloud.net.cn/tutorial/vue3-pinia.html 、https://uniapp.dcloud.net.cn/tutorial/typescript-subject.html
