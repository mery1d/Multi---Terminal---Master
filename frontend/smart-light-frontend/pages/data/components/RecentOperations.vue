<template>
  <view class="operations-card">
    <text class="card-title">最近操作记录</text>
    <scroll-view scroll-y class="operations-list">
      <view class="operation-item" v-for="(item, index) in recentOperations" :key="index">
        <view class="operation-header">
          <text class="operation-action">{{item.action}}</text>
          <text class="operation-time">{{item.time}}</text>
        </view>
        <text class="operation-value">{{item.value}}</text>
      </view>
      
      <view v-if="recentOperations.length === 0" class="empty-state">
        <text>暂无操作记录</text>
      </view>
    </scroll-view>
  </view>
</template>

<script setup>
import { defineProps } from 'vue';

// 定义属性
const props = defineProps({
  recentOperations: {
    type: Array,
    default: () => [
      { time: '14:30', action: '设备开启', value: '主设备' },
      { time: '13:45', action: '模式切换', value: '睡眠模式' },
      { time: '10:20', action: '亮度调整', value: '亮度: 75%' },
      { time: '09:15', action: '屏幕色温调整', value: '色温: 4500K' },
      { time: '08:45', action: '设备关闭', value: '主设备' }
    ]
  }
});
</script>

<style lang="scss" scoped>
.operations-card {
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

.operations-list {
  max-height: 400rpx;
  
  .operation-item {
    padding: 24rpx 0;
    border-bottom: 1rpx solid #f3f4f6;
    
    .operation-header {
      display: flex;
      justify-content: space-between;
      align-items: center;
      margin-bottom: 12rpx;
      
      .operation-action {
        font-size: 28rpx;
        font-weight: 500;
        color: #111827;
      }
      
      .operation-time {
        font-size: 24rpx;
        color: #9ca3af;
      }
    }
    
    .operation-value {
      font-size: 26rpx;
      color: #6b7280;
    }
  }
  
  .operation-item:last-child {
    border-bottom: none;
  }
  
  .empty-state {
    text-align: center;
    padding: 64rpx 0;
    color: #9ca3af;
    font-size: 28rpx;
  }
}
</style>