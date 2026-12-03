import { describe, expect, it } from 'vitest'
import { visibleConfig, type DeviceView } from '../src/domain/device'

describe('设备配置显示边界', () => {
  it.each(['disconnected', 'synchronizing', 'stale'] as const)('状态 %s 不显示有效配置', (kind) => {
    expect(visibleConfig({ kind })).toBeNull()
  })
  it('仅就绪快照提供配置视图', () => {
    const view: DeviceView = { kind: 'ready', config: { weightLabel: '测试档', level: 5, min: 1, max: 10 }, statusLabel: '测试' }
    expect(visibleConfig(view)).toEqual(view.config)
  })
})
