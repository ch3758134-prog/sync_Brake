<template>
  <view class="screen">
    <text class="heading">设置</text>
    <text class="subheading">设备管理与应用信息</text>
    <text class="section-title">设备管理</text>
    <view class="panel rows">
      <SettingRow label="设备连接" value="未连接" navigable @select="openDevice" />
      <SettingRow label="首次设置" detail="连接设备 · 选择重量档 · 初始制动力" navigable @select="openSetup" />
      <SettingRow label="设备信息" detail="型号、固件版本与身份" navigable @select="openInfo" />
    </view>
    <text class="section-title">应用信息</text>
    <view class="panel rows">
      <SettingRow label="语言" value="简体中文" />
      <SettingRow label="当前工程版本" value="0.1.0" />
    </view>
  </view>
</template>

<script setup lang="ts">
import SettingRow from '../../components/SettingRow.vue'
const openDevice = () => uni.navigateTo({ url: '/pages/device/index' })
const openSetup = () => uni.navigateTo({ url: '/pages/setup/index' })
const openInfo = () => uni.navigateTo({ url: '/pages/info/index' })
</script>
