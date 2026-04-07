<template>
  <view class="action-card">
    <text class="card-title">设备操作</text>
    <view class="action-list">
      <view class="action-item" @tap="handleRestart">
        <text class="action-icon">🔄</text>
        <text class="action-text">重启设备</text>
      </view>
      <view class="action-item" @tap="handleReset">
        <text class="action-icon">🔄</text>
        <text class="action-text">恢复出厂设置</text>
      </view>
      <view class="action-item delete" @tap="handleDelete">
        <text class="action-icon">🗑️</text>
        <text class="action-text">删除设备</text>
      </view>
    </view>
  </view>
</template>

<script setup>
import { defineEmits } from 'vue';

// 定义事件
const emit = defineEmits(['restart', 'reset', 'delete']);

// 处理重启设备
const handleRestart = () => {
  emit('restart');
};

// 处理恢复出厂设置
const handleReset = () => {
  emit('reset');
};

// 处理删除设备
const handleDelete = () => {
  emit('delete');
};
</script>

<style lang="scss" scoped>
.action-card {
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

.action-list {
  .action-item {
    display: flex;
    align-items: center;
    padding: 32rpx 0;
    border-bottom: 1px solid #f3f4f6;
    
    &:last-child {
      border-bottom: none;
    }
    
    &.delete {
      color: #ef4444;
    }
    
    .action-icon {
      font-size: 40rpx;
      margin-right: 24rpx;
    }
    
    .action-text {
      font-size: 28rpx;
    }
  }
}
</style>