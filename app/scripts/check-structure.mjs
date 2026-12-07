import assert from 'node:assert/strict'
import { existsSync, readFileSync } from 'node:fs'

const root = new URL('../', import.meta.url)
const read = path => readFileSync(new URL(path, root), 'utf8')
const exists = path => existsSync(new URL(path, root))

// 原生 HBuilderX 工程：入口及配置在根目录，不依赖 npm 软件库。
for (const path of ['App.vue', 'main.js', 'manifest.json', 'pages.json', 'uni.scss', 'index.html']) {
  assert(exists(path), '缺少入口文件: ' + path)
}
for (const path of ['src/', 'vite.config.ts', 'vitest.config.ts', 'package-lock.json']) {
  assert(!exists(path), '不应保留 CLI 工程文件: ' + path)
}
const pkg = JSON.parse(read('package.json'))
assert.equal(Object.keys(pkg.dependencies ?? {}).length, 0)
assert.equal(Object.keys(pkg.devDependencies ?? {}).length, 0)
assert(read('main.js').includes('return { app, Pinia }'))
assert(read('index.html').includes('src="/main.js"'))

const config = JSON.parse(read('pages.json'))
const paths = new Set(config.pages.map(page => page.path))
const tabs = new Set(config.tabBar.list.map(page => page.pagePath))
assert.equal(paths.size, config.pages.length)
assert.equal(paths.size, 9)
assert.equal(tabs.size, 4)
for (const path of tabs) assert(paths.has(path))
for (const path of paths) {
  const source = read(path + '.vue')
  for (const match of source.matchAll(/uni\.(navigateTo|switchTab)\(\{\s*url:\s*'\/([^']+)'/g)) {
    assert(paths.has(match[2]), '未知路由: ' + match[2])
    assert.equal(tabs.has(match[2]), match[1] === 'switchTab', '路由调用类型错误: ' + match[2])
  }
}
const manifest = JSON.parse(read('manifest.json'))
assert.equal(manifest.vueVersion, '3')
assert.equal(manifest['app-plus'].distribute.android.permissions.length, 0)
assert(read('stores/device.ts').includes("kind: 'disconnected'"))
console.log('PASS: HBuilderX root, zero npm dependencies, 9 routes, 4 tabs, navigation mode, offline default')
