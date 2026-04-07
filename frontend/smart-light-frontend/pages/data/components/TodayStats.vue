<template>
  <view class="stats-card">
    <text class="card-title">今日使用统计</text>
    <view class="stats-grid">
      <view class="stat-item">
        <text class="stat-value">{{stats.turnOnCount}}</text>
        <text class="stat-label">开启次数</text>
      </view>
      <view class="stat-item">
        <text class="stat-value">{{stats.usageTime}}</text>
        <text class="stat-label">使用时长</text>
      </view>
    </view>
  </view>
</template>

<script setup>
import { defineProps } from 'vue';

// 定义属性
const props = defineProps({
  stats: {
    type: Object,
    default: () => ({
      turnOnCount: 8,
      usageTime: '4小时20分'
    })
  }
});
</script>

<style lang="scss" scoped>
.stats-card {
  background: white;
  border-radius: 24rpx;
  padding: 32rpx;
  margin-bottom: 32rpx;
  box-shadow: 0 2px 8px rgba(0, 0, 0, 0.05);
  width: 100%;
  box-sizing: border-box;
}

.card-title {
  font-size: 32rpx;
  font-weight: 600;
  color: #111827;
  margin-bottom: 32rpx;
  display: block;
}

.stats-grid {
  display: grid;
  grid-template-columns: 1fr 1fr;
  gap: 32rpx;
}

.stat-item {
  text-align: center;
  
  .stat-value {
    display: block;
    font-size: 48rpx;
    font-weight: 700;
    color: #111827;
    margin-bottom: 8rpx;
  }
  
  .stat-label {
    font-size: 28rpx;
    color: #6b7280;
  }
}
</style>