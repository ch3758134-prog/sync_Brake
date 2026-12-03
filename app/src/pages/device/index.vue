<template>
  <view class="screen">
    <text class="heading">添加设备</text>
    <text class="subheading">连接兼容的拖挂制动控制器</text>
    <view class="panel">
      <text class="status-large">尚未扫描</text>
      <text class="muted">当前界面阶段没有蓝牙适配器实现，不会扫描或连接真实设备。</text>
      <button class="primary" disabled>扫描设备</button>
    </view>
    <button class="secondary" @tap="goBack">返回</button>
  </view>
</template>
<script setup lang="ts">
const goBack = () => uni.navigateBack()
</script>
