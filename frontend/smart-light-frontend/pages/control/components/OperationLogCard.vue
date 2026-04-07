<template>
  <CollapsibleSettingCard title="操作记录" :initiallyCollapsed="true">
    <view class="log-container">
      <view v-if="logs.length === 0" class="log-empty">
        <text>暂无操作记录</text>
      </view>
      <view v-else class="log-list">
        <view v-for="(log, index) in logs" :key="index" class="log-item">
          <view class="log-time">{{ log.time }}</view>
          <view class="log-content">
            <text class="log-action">{{ log.action }}</text>
            <text class="log-value" v-if="log.value">{{ log.value }}</text>
          </view>
        </view>
      </view>
      <button 
        v-if="logs.length > 0"
        class="clear-logs-btn" 
        @tap="clearLogs"
        size="mini"
        type="warn">
        清空日志
      </button>
    </view>
  </CollapsibleSettingCard>
</template>

<script setup>
import { defineProps, defineEmits } from 'vue';
import CollapsibleSettingCard from './CollapsibleSettingCard.vue';

const props = defineProps({
  logs: {
    type: Array,
    default: () => []
  }
});

const emit = defineEmits(['clearLogs']);

const clearLogs = () => {
  emit('clearLogs');
};
</script>

<style scoped>
.log-container {
  display: flex;
  flex-direction: column;
  gap: 20rpx;
}

.log-empty {
  text-align: center;
  color: #9ca3af;
  font-size: 28rpx;
  padding: 40rpx 0;
}

.log-list {
  display: flex;
  flex-direction: column;
  gap: 16rpx;
}

.log-item {
  display: flex;
  flex-direction: column;
  padding: 20rpx;
  background: rgba(249, 250, 251, 0.8);
  border-radius: 16rpx;
  border-left: 4rpx solid #3b82f6;
}

.log-time {
  font-size: 24rpx;
  color: #6b7280;
  margin-bottom: 8rpx;
}

.log-content {
  display: flex;
  flex-direction: column;
  gap: 4rpx;
}

.log-action {
  font-size: 28rpx;
  color: #1f2937;
  font-weight: 500;
}

.log-value {
  font-size: 26rpx;
  color: #3b82f6;
  font-weight: 600;
}

.clear-logs-btn {
  margin-top: 20rpx;
  background: #ef4444;
  color: white;
  border-radius: 12rpx;
  font-size: 26rpx;
  padding: 16rpx 32rpx;
}

/* 响应式设计 */
@media (max-width: 768rpx) {
  .log-item {
    padding: 16rpx;
  }
  
  .log-action {
    font-size: 26rpx;
  }
  
  .log-value {
    font-size: 24rpx;
  }
}
</style>