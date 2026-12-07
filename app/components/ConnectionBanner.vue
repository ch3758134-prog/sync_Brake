<template>
  <view class="connection">
    <view class="dot"></view>
    <view class="body">
      <text class="label">{{ label }}</text>
      <text class="hint">{{ detail }}</text>
    </view>
    <button v-if="showConnect" class="connect" @tap="$emit('connect')">添加</button>
  </view>
</template>

<script setup lang="ts">
defineProps<{ label: string; detail: string; showConnect: boolean }>()
defineEmits<{ connect: [] }>()
</script>

<style scoped>
.connection { display: flex; align-items: center; background: #fff; border: 1px solid #e8edf3; border-radius: 24rpx; padding: 22rpx; margin: 20rpx 0; }
.dot { height: 16rpx; width: 16rpx; border-radius: 50%; background: #94a3b8; margin-right: 16rpx; }
.body { flex: 1; }
.label { display: block; font-weight: 600; font-size: 29rpx; }
.hint { display: block; font-size: 23rpx; color: #64748b; margin-top: 6rpx; }
.connect { padding: 0 24rpx; height: 66rpx; line-height: 66rpx; font-size: 25rpx; border-radius: 16rpx; color: #1765d8; background: #eaf1fb; margin: 0; }
</style>
