<template>
  <view class="environment-card">
    <text class="card-title">环境监测</text>
    <view class="environment-grid">
      <view class="env-item">
        <view class="env-icon">🌡️</view>
        <text class="env-value">{{ temperature }}°C</text>
        <text class="env-label">温度</text>
      </view>
      <view class="env-divider"></view>
      <view class="env-item">
        <view class="env-icon">💧</view>
        <text class="env-value">{{ humidity }}%</text>
        <text class="env-label">湿度</text>
      </view>
      <view class="env-divider"></view>
      <view class="env-item">
        <view class="env-icon">⏰</view>
        <text class="env-value">{{ lastUpdateTime }}</text>
        <text class="env-label">更新</text>
      </view>
    </view>
  </view>
</template>

<script setup>
const props = defineProps({
  temperature: {
    type: Number,
    default: 25
  },
  humidity: {
    type: Number,
    default: 45
  },
  lastUpdateTime: {
    type: String,
    default: '--:--'
  }
});
</script>

<style lang="scss" scoped>
.environment-card {
  background: rgba(255, 255, 255, 0.95);
  border-radius: 32rpx;
  padding: 32rpx;
  margin-bottom: 24rpx;
  box-shadow: 0 8rpx 32rpx rgba(0, 0, 0, 0.1);
  backdrop-filter: blur(20px);
  border: 1rpx solid rgba(255, 255, 255, 0.2);
}

.card-title {
  font-size: 32rpx;
  font-weight: 600;
  color: #1f2937;
  margin-bottom: 24rpx;
  display: block;
}

.environment-grid {
  display: flex;
  justify-content: space-around;
  align-items: center;
}

.env-item {
  display: flex;
  flex-direction: column;
  align-items: center;
  gap: 16rpx;
}

.env-icon {
  font-size: 48rpx;
  margin-bottom: 8rpx;
}

.env-value {
  font-size: 40rpx;
  font-weight: 700;
  color: #1f2937;
}

.env-label {
  font-size: 24rpx;
  color: #6b7280;
}

.env-divider {
  width: 2rpx;
  height: 80rpx;
  background: #e5e7eb;
}

@media (max-width: 768rpx) {
  .environment-grid {
    flex-direction: column;
    gap: 20rpx;
  }
  
  .env-divider {
    width: 80rpx;
    height: 2rpx;
  }
}
</style>