<template>
  <view class="screen">
    <text class="eyebrow">制动控制</text>
    <text class="heading">{{ zh.product }}</text>
    <ConnectionBanner :label="zh.disconnected" detail="尚未读取控制器数据" :show-connect="true" @connect="openDevice" />
    <BrakeLevelControl :level="device.config?.level ?? null" :minimum="device.config?.min ?? 0" :maximum="device.config?.max ?? 0" :disabled="true" />
    <view class="panel rows">
      <SettingRow :label="zh.weight" :value="device.config?.weightLabel ?? '未读取'" navigable @select="openWeight" />
      <SettingRow label="当前状态" value="未知" navigable @select="openStatus" />
    </view>
    <view class="notice">连接并同步控制器后，才能查看和调整实际制动设置。</view>
  </view>
</template>

<script setup lang="ts">
import ConnectionBanner from '../../components/ConnectionBanner.vue'
import BrakeLevelControl from '../../components/BrakeLevelControl.vue'
import SettingRow from '../../components/SettingRow.vue'
import { useDeviceStore } from '../../stores/device'
import { zh } from '../../i18n/zh-CN'
const device = useDeviceStore()
const openDevice = () => uni.navigateTo({ url: '/pages/device/index' })
const openWeight = () => uni.navigateTo({ url: '/pages/weight/index' })
const openStatus = () => uni.switchTab({ url: '/pages/status/index' })
</script>
