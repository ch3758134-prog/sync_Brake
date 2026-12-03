<template>
  <view class="brake-card">
    <text class="caption">制动力</text>
    <view class="meter">
      <view class="ring"></view>
      <view class="readout">
        <text class="number">{{ level === null ? '—' : level }}</text>
        <text class="range">{{ level === null ? '未读取' : ' / ' + maximum }}</text>
      </view>
    </view>
    <view class="controls">
      <button class="adjust" :disabled="disabled || level === null || level <= minimum" @tap="$emit('decrease')">−</button>
      <text class="hint">{{ disabled ? '连接设备后调节' : '当前重量档内调节' }}</text>
      <button class="adjust" :disabled="disabled || level === null || level >= maximum" @tap="$emit('increase')">＋</button>
    </view>
  </view>
</template>

<script setup lang="ts">
defineProps<{ level: number | null; minimum: number; maximum: number; disabled: boolean }>()
defineEmits<{ increase: []; decrease: [] }>()
</script>

<style scoped>
.brake-card { background: #fff; border: 1px solid #e8edf3; border-radius: 28rpx; padding: 30rpx 28rpx 28rpx; margin-bottom: 22rpx; }
.caption { display: block; font-weight: 600; font-size: 32rpx; }
.meter { height: 292rpx; position: relative; display: flex; align-items: center; justify-content: center; }
.ring { position: absolute; width: 240rpx; height: 240rpx; border: 16rpx solid #e1e8f1; border-bottom-color: transparent; border-radius: 50%; box-sizing: border-box; }
.readout { display: flex; flex-direction: column; align-items: center; }
.number { font-weight: 700; font-size: 92rpx; line-height: 1; color: #172538; }
.range { color: #64748b; font-size: 26rpx; margin-top: 14rpx; }
.controls { display: flex; align-items: center; justify-content: space-between; }
.adjust { margin: 0; width: 96rpx; height: 88rpx; line-height: 88rpx; padding: 0; color: #1765d8; background: #eaf1fb; border-radius: 22rpx; font-size: 48rpx; }
.adjust[disabled] { background: #eef2f6; color: #a0aebd; }
.hint { color: #64748b; font-size: 24rpx; }
</style>
