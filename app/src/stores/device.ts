import { computed, shallowRef } from 'vue'
import { defineStore } from 'pinia'
import { visibleConfig, type DeviceView } from '../domain/device'

// A1 不提供连接或写入入口，生产默认永远是未连接；后续由应用服务更新投影。
export const useDeviceStore = defineStore('device', () => {
  const view = shallowRef<DeviceView>({ kind: 'disconnected' })
  const config = computed(() => visibleConfig(view.value))
  return { view, config }
})
