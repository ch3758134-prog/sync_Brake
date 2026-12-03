<template>
  <view class="screen">
    <text class="heading">设备状态</text>
    <text class="subheading">查看控制器工作状态和诊断信息</text>
    <view class="panel status-panel">
      <view class="status-symbol">—</view>
      <text class="status-large">状态未知</text>
      <text class="muted">尚未连接并同步设备</text>
    </view>
    <text class="section-title">设备概况</text>
    <view class="panel rows">
      <SettingRow label="连接状态" value="未连接" />
      <SettingRow label="制动状态" value="未知" />
      <SettingRow label="故障状态" value="未知" />
      <SettingRow label="故障记录" navigable @select="openFaults" />
      <SettingRow label="设备信息" navigable @select="openInfo" />
    </view>
    <view class="notice">手机离线不代表控制器故障，也不能确认制动系统正常。</view>
  </view>
</template>

<script setup lang="ts">
import SettingRow from '../../components/SettingRow.vue'
const openFaults = () => uni.navigateTo({ url: '/pages/faults/index' })
const openInfo = () => uni.navigateTo({ url: '/pages/info/index' })
</script>

<style scoped>
.status-panel { text-align: center; padding: 44rpx 28rpx; }
.status-symbol { margin: 0 auto 20rpx; width: 108rpx; height: 108rpx; line-height: 108rpx; border-radius: 50%; background: #e8edf3; color: #64748b; font-size: 54rpx; }
</style>
