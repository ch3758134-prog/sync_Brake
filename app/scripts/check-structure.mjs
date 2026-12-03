import assert from 'node:assert/strict'
import { existsSync, readFileSync, readdirSync } from 'node:fs'
import { join } from 'node:path'

const src = new URL('../src/', import.meta.url)
const config = JSON.parse(readFileSync(new URL('pages.json', src), 'utf8'))
const paths = new Set(config.pages.map(page => page.path))
assert.equal(paths.size, config.pages.length)
assert.equal(config.tabBar.list.length, 4)
for (const item of config.tabBar.list) assert(paths.has(item.pagePath))
for (const path of paths) {
  const url = new URL(path + '.vue', src)
  assert(existsSync(url), path)
  const source = readFileSync(url, 'utf8')
  for (const match of source.matchAll(/url: '\/([^']+)'/g)) assert(paths.has(match[1]), match[1])
}
assert.equal(JSON.parse(readFileSync(new URL('manifest.json', src), 'utf8')).vueVersion, '3')
console.log('PASS: route files, unique routes, four tabs, navigation targets and Vue version')
