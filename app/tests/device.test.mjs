import assert from 'node:assert/strict'
import { test } from 'node:test'
import { visibleConfig } from '../domain/device.ts'

for (const kind of ['disconnected', 'synchronizing', 'stale']) {
  test(kind + ' 不展示实时配置', () => {
    assert.equal(visibleConfig({ kind }), null)
  })
}

test('仅就绪快照提供配置视图', () => {
  const config = { weightLabel: '测试档', level: 5, min: 1, max: 10 }
  assert.deepEqual(visibleConfig({ kind: 'ready', config, statusLabel: '测试' }), config)
})
