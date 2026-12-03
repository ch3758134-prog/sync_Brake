<template>
  <view class="screen">
    <text class="heading">首次设置</text>
    <text class="subheading">连接控制器并完成初始制动配置</text>
    <view class="panel rows">
      <SettingRow label="01 连接设备" detail="确认设备身份并读取能力" navigable @select="openDevice" />
      <SettingRow label="02 选择重量档" detail="连接并同步后可用" disabled />
      <SettingRow label="03 设置初始制动力" detail="依据设备支持范围" disabled />
    </view>
    <view class="notice">当前仅实现页面和流程入口。没有设备确认，不得完成实际配置。</view>
    <button class="primary" @tap="openDevice">添加设备</button>
  </view>
</template>
<script setup lang="ts">
import SettingRow from '../../components/SettingRow.vue'
const openDevice = () => uni.navigateTo({ url: '/pages/device/index' })
</script>
