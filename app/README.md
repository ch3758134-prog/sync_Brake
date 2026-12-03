# 拖挂制动器 App — A0/A1

研发代号 BrakeSync，仅用于仓库及工程标识。用户可见名称暂用功能性名称，品牌未冻结。本次为实际 Vue 3/TypeScript uni-app 源码，不复用旧 Flutter、Blue_APP 业务、蓝牙或加密代码。

## 工具链
参考 DCloud 官方 Vue3/Vite CLI 模板（https://uniapp.dcloud.net.cn/quickstart-cli.html；https://gitee.com/dcloud/uni-preset-vue/blob/vite/package.json），统一 DCloud 版本 3.0.0-5030420261029002；依赖安装与实际兼容性尚未验证。Node 20/22。网络恢复后在本目录执行 npm install，确认并提交生成的 package-lock.json，然后 npm run check:structure、npm run typecheck、npm test、npm run build:h5。锁文件未生成，不声称可复现构建已完成。HBuilderX 导入本目录，使用实际 AppID 和运行基座验证；CLI App 资源构建不等于安装包。无发布身份、无真实设备权限。

## 页面
四个原生 TabBar 首页/配置/状态/设置；独立设备、首次设置、重量档、设备信息、故障记录路由。统一组件、SCSS 与最小 Pinia 投影。A1 默认未连接，禁用实际设置及扫描，不假装连接、正常或无故障。未启用选配、高级调节及多配置不显示。A2 后由应用服务实现真实状态、配置事务及可测试模拟入口；A3 才接入真实 BLE。无控制命令。

## 验收
本轮源码与路径静态检查；npm 访问失败，依赖安装、类型检查、Vitest、H5/App 构建、Android/iOS 真机均未完成。现有仓库根 Flutter CI 不在本次授权范围，需另行处理。
