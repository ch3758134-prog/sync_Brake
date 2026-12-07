<template>
  <view class="screen">
    <text class="heading">选择重量档</text>
    <text class="subheading">根据房车重量选择控制器支持的档位</text>
    <view class="panel">
      <text class="status-large">暂无可用档位</text>
      <text class="muted">需要连接控制器并读取实际支持的重量区间。本工程不预设标定值。</text>
      <button class="primary" disabled>确认</button>
    </view>
    <button class="secondary" @tap="openDevice">添加设备</button>
  </view>
</template>
<script setup lang="ts">
const openDevice = () => uni.navigateTo({ url: '/pages/device/index' })
</script>
