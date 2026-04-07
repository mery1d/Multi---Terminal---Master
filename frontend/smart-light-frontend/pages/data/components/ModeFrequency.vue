<template>
  <view class="frequency-card">
    <text class="card-title">模式使用频率</text>
    <view class="frequency-list">
      <view class="frequency-item" v-for="(item, index) in modeFrequency" :key="index">
        <view class="item-info">
          <text class="mode-name">{{item.mode}}</text>
          <text class="usage-count">{{item.count}}次</text>
        </view>
        <view class="progress-bar">
          <view 
            class="progress-fill"
            :style="{ width: item.percentage }"
          ></view>
        </view>
      </view>
    </view>
  </view>
</template>

<script setup>
import { defineProps } from 'vue';

// 定义属性
const props = defineProps({
  modeFrequency: {
    type: Array,
    default: () => [
      { mode: '自动模式', count: 24, percentage: '80%' },
      { mode: '睡眠模式', count: 16, percentage: '60%' },
      { mode: '阅读模式', count: 12, percentage: '40%' },
      { mode: '手动模式', count: 8, percentage: '25%' }
    ]
  }
});
</script>

<style lang="scss" scoped>
.frequency-card {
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

.frequency-list {
  gap: 24rpx;
}

.frequency-item {
  margin-bottom: 24rpx;
  
  .item-info {
    display: flex;
    justify-content: space-between;
    align-items: center;
    margin-bottom: 12rpx;
    
    .mode-name {
      font-size: 28rpx;
      color: #374151;
    }
    
    .usage-count {
      font-size: 24rpx;
      color: #6b7280;
    }
  }
  
  .progress-bar {
    width: 100%;
    height: 12rpx;
    background: #f3f4f6;
    border-radius: 6rpx;
    overflow: hidden;
    
    .progress-fill {
      height: 100%;
      background: linear-gradient(90deg, #4f46e5 0%, #7c3aed 100%);
      border-radius: 6rpx;
      transition: width 0.3s ease;
    }
  }
}

.frequency-item:last-child {
  margin-bottom: 0;
}
</style>