<template>
  <view class="log-card">
    <view class="log-header" @tap="toggleVisibility">
      <text class="log-title">操作记录</text>
      <view class="log-actions">
        <text class="log-count">{{logs.length}}条</text>
        <image 
          src="/static/images/arrow-up.png"
          class="toggle-icon"
        ></image>
      </view>
    </view>
    
    <!-- 默认展开内容区域，让用户能直接看到清空按钮 -->
    <view class="log-content">
      <view class="log-operations">
        <view class="log-item" v-for="(item, index) in logs" :key="index">
          <view class="log-time">
            {{item.time}}
          </view>
          <view class="log-info">
            <view class="log-action">{{item.action}}</view>
            <view class="log-value">{{item.value}}</view>
          </view>
        </view>
        
        <view v-if="logs.length === 0" class="empty-logs">
          <text>暂无操作记录</text>
        </view>
      </view>
      
      <view class="log-footer">
        <button class="clear-btn" @tap="handleClear">清空日志</button>
      </view>
    </view>
  </view>
</template>

<script setup>
import { defineProps, defineEmits } from 'vue';

// 定义属性
const props = defineProps({
  logs: {
    type: Array,
    default: () => []
  }
});

// 定义事件
const emit = defineEmits(['clearLogs']);

// 移除visible状态，默认显示内容区域

// 切换可见性的方法保持不变，以备后续需要
const toggleVisibility = () => {
  // 这个方法现在可以留空或者移除
  // 如果需要恢复折叠功能，可以添加逻辑
};

// 清空日志
const handleClear = () => {
  emit('clearLogs');
};
</script>

<style lang="scss" scoped>
.log-card {
  background: white;
  border-radius: 24rpx;
  box-shadow: 0 2px 8px rgba(0, 0, 0, 0.05);
  width: 100%;
  box-sizing: border-box;
}

.log-header {
  display: flex;
  justify-content: space-between;
  align-items: center;
  padding: 32rpx;
  cursor: pointer;
  
  .log-title {
    font-size: 32rpx;
    font-weight: 600;
    color: #111827;
  }
  
  .log-actions {
    display: flex;
    align-items: center;
    
    .log-count {
      font-size: 24rpx;
      color: #9ca3af;
      margin-right: 12rpx;
    }
    
    .toggle-icon {
      width: 24rpx;
      height: 24rpx;
      transition: transform 0.3s ease;
    }
  }
}

.log-content {
  padding: 0 32rpx 32rpx;
  
  .log-operations {
    /* 调整最大高度，减少与RecentOperations组件的视觉冲突 */
    max-height: 600rpx;
    overflow-y: auto;
    margin-bottom: 24rpx;
    
    /* 美化滚动条样式 */
    &::-webkit-scrollbar {
      width: 8rpx;
    }
    
    &::-webkit-scrollbar-track {
      background: #f1f1f1;
      border-radius: 4rpx;
    }
    
    &::-webkit-scrollbar-thumb {
      background: #ccc;
      border-radius: 4rpx;
    }
    
    &::-webkit-scrollbar-thumb:hover {
      background: #aaa;
    }
    
    .log-item {
      display: flex;
      padding: 24rpx 0;
      border-bottom: 1rpx solid #f3f4f6;
      
      .log-time {
        width: 180rpx;
        font-size: 24rpx;
        color: #9ca3af;
        flex-shrink: 0;
      }
      
      .log-info {
        flex: 1;
        
        .log-action {
          font-size: 28rpx;
          color: #111827;
          margin-bottom: 8rpx;
        }
        
        .log-value {
          font-size: 26rpx;
          color: #6b7280;
        }
      }
    }
    
    .log-item:last-child {
      border-bottom: none;
    }
    
    .empty-logs {
      text-align: center;
      padding: 64rpx 0;
      color: #9ca3af;
      font-size: 28rpx;
    }
  }
  
  .log-footer {
    text-align: center;
    
    .clear-btn {
      background: #f9fafb;
      color: #6b7280;
      font-size: 26rpx;
      padding: 16rpx 60rpx;
      border-radius: 40rpx;
      box-shadow: none;
    }
  }
}

/* 响应式设计 */
@media screen and (max-width: 375px) {
  .log-item {
    flex-direction: column;
    
    .log-time {
      width: auto;
      margin-bottom: 12rpx;
    }
  }
}
</style>