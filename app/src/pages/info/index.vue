<template>
  <view class="screen">
    <text class="heading">设备信息</text>
    <text class="subheading">连接设备后读取真实身份和版本</text>
    <view class="panel rows">
      <SettingRow label="设备型号" value="未读取" />
      <SettingRow label="序列号" value="未读取" />
      <SettingRow label="固件版本" value="未读取" />
      <SettingRow label="协议版本" value="未读取" />
    </view>
  </view>
</template>
<script setup lang="ts">
import SettingRow from '../../components/SettingRow.vue'
</script>
