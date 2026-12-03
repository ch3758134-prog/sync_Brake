<template>
  <view class="screen">
    <text class="heading">制动配置</text>
    <text class="subheading">管理当前房车的制动设置</text>
    <text class="section-title">当前设置</text>
    <view class="panel rows">
      <SettingRow :label="zh.weight" :value="device.config?.weightLabel ?? '未读取'" navigable @select="openWeight" />
      <SettingRow :label="zh.strength" :value="device.config ? String(device.config.level) : '未读取'" navigable @select="openHome" />
    </view>
    <view class="notice">重量档与档内制动力独立。具体档位、等级和扩展能力需由控制器确认。</view>
  </view>
</template>

<script setup lang="ts">
import SettingRow from '../../components/SettingRow.vue'
import { useDeviceStore } from '../../stores/device'
import { zh } from '../../i18n/zh-CN'
const device = useDeviceStore()
const openWeight = () => uni.navigateTo({ url: '/pages/weight/index' })
const openHome = () => uni.switchTab({ url: '/pages/home/index' })
</script>
