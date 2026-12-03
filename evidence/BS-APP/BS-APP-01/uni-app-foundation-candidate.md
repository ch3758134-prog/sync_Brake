# BrakeSync App 基础工程候选：uni-app / Vue 3

## 负责人直接指示
参考 Blue_APP 仅手机 App 工程框架，不研究或移植其 BLE、EPB、绑定、加密和业务功能；建立干净、轻量的基础工程。Blue_APP@e7cda033165bf3dbb317226554e04338bc7a7541 参考入口、manifest、路由、HBuilderX 工程组织。替代此前 Flutter/Kotlin 优先候选，正式落位仍需 BS-MGR 更新 #7。无业务代码复用。

## 实际本地候选
已生成交付给负责人的 BrakeSync-uni-app.zip，SHA256: 89e9375dd94c62c09f27ed8e5761d67f3a1ab5d790f4d1cfb35947010668cca3。该 ZIP 是本次对话附件，未上传仓库。8 个源码及说明文件：
- app/main.js: createSSRApp(App)，返回 {app}。
- app/App.vue: onLaunch 日志与全局样式。
- app/manifest.json: name BrakeSync，versionName 0.1.0，versionCode 1，vueVersion 3，app-plus 基础配置，独立 DCloud AppID 留空待获取，未申请蓝牙权限。
- app/pages.json: 唯一启动页 pages/index/index、全局导航样式。
- app/index.html: H5 根节点及 main.js 入口。
- app/pages/index/index.vue: Vue 3 script setup/ref，显示 BrakeSync、基础工程、未连接控制器；点击测试界面交互后更新文本。无设备逻辑。
- app/.gitignore: 排除 unpackage、node_modules、dist、IDE 本地配置、签名文件。
- app/README.md: 导入 HBuilderX、运行及验收说明。
版本号仅候选标记，样式为临时验证页；不冻结产品 UI、发布身份或系统支持版本。

## 证据及验收
本地 JSON 解析、路由文件存在、Vue 版本、AppID 隔离、入口和按钮处理函数存在检查 PASS；Node 对 main.js 和两个 SFC script 的 JS 语法检查 PASS；ZIP 完整性 PASS。不是 Vue 模板编译、HBuilderX Build PASS 或真机通过。HBuilderX 5.26 参考工具链；运行浏览器、Android 标准基座、iOS 均 NOT_RUN。AppID 由实际 DCloud 项目申请。官方依据 https://uniapp.dcloud.net.cn/tutorial/project.html 、https://uniapp.dcloud.net.cn/collocation/main.html 、https://uniapp.dcloud.net.cn/tutorial/app-base.html 。

## 请求管理授权
#7 revision 2 明确只允许 Markdown/JSON 专属成果写入；保留 app/ 旧 Flutter 文件，不改现有 .github/workflows/app-static.yml。请 BS-MGR 据负责人指示更新 #7，正式批准 uni-app Vue 3 最小工程，限定正常提交替换 app/ 旧文件，并明确旧 Flutter 专用工作流的移除/替换权限，避免无效 CI。固定 app 分支，不新建分支、不合并、不强推。正式落位后以实际 HBuilderX 构建和点击验证为验收，不涉及蓝牙或制动。
