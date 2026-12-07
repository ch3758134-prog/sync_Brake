<template>
  <view class="setting-row" :class="{ inactive: disabled }" @tap="activate">
    <view class="labels">
      <text class="label">{{ label }}</text>
      <text v-if="detail" class="detail">{{ detail }}</text>
    </view>
    <text v-if="value" class="value">{{ value }}</text>
    <text v-if="navigable && !disabled" class="chevron">›</text>
  </view>
</template>

<script setup lang="ts">
const props = withDefaults(defineProps<{
  label: string
  detail?: string
  value?: string
  navigable?: boolean
  disabled?: boolean
}>(), { navigable: false, disabled: false })
const emit = defineEmits<{ select: [] }>()
function activate() {
  if (props.navigable && !props.disabled) emit('select')
}
</script>

<style scoped>
.setting-row { display: flex; align-items: center; min-height: 104rpx; padding: 14rpx 0; box-sizing: border-box; border-bottom: 1px solid #edf0f4; }
.setting-row:last-child { border-bottom: 0; }
.labels { flex: 1; min-width: 0; }
.label { display: block; font-weight: 600; font-size: 29rpx; }
.detail { display: block; color: #64748b; font-size: 24rpx; margin-top: 7rpx; }
.value { color: #64748b; font-size: 26rpx; margin-left: 16rpx; }
.chevron { color: #64748b; font-size: 42rpx; margin-left: 16rpx; }
.inactive .label { color: #64748b; }
</style>
