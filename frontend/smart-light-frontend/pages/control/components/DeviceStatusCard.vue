<template>
  <view class="device-card">
    <view class="device-header">
      <view class="device-info">
        <text class="device-name">{{ deviceName }}</text>
        <view class="device-status">
          <text :class="['status-dot', online ? 'online' : 'offline']">●</text>
          <text class="status-text">{{ online ? '在线' : '离线' }}</text>
          <text :class="['connection-status', { connected: socketConnected }]">
            {{ socketConnected ? '实时' : '轮询' }}
          </text>
        </view>
      </view>
      
      <switch 
        :checked="powerOn" 
        :disabled="!online" 
        @change="handlePowerChange" 
        class="power-switch"
        color="#FF6B35">
      </switch>
    </view>
    
    <view class="device-stats">
      <view class="stat-item">
        <text class="stat-label">亮度</text>
        <text class="stat-value">{{ deskLight }}%</text>
      </view>
      <view class="stat-divider"></view>
      <view class="stat-item">
        <text class="stat-label">模式</text>
        <text class="stat-value">{{ getSceneModeLabel(sceneMode) }}</text>
      </view>
    </view>
  </view>
</template>

<script setup>
import { defineProps, defineEmits } from 'vue';
import { getModeInfo } from '@/pages/index/config/lightModes.js';

const props = defineProps({
  deviceName: {
    type: String,
    default: '智能台灯'
  },
  online: {
    type: Boolean,
    default: true
  },
  powerOn: {
    type: Boolean,
    default: false
  },
  deskLight: {
    type: Number,
    default: 50
  },
  sceneMode: {
    type: String,
    default: 'normal'
  },
  socketConnected: {
    type: Boolean,
    default: false
  }
});

const emit = defineEmits(['powerChange']);

const handlePowerChange = (e) => {
  emit('powerChange', e);
};

const getSceneModeLabel = (mode) => {
  return getModeInfo(mode)?.label || '普通模式';
};
</script>

<style lang="scss" scoped>
.device-card {
  background: rgba(255, 255, 255, 0.95);
  border-radius: 32rpx;
  padding: 32rpx;
  margin-bottom: 24rpx;
  box-shadow: 0 8rpx 32rpx rgba(0, 0, 0, 0.1);
  backdrop-filter: blur(20px);
  border: 1rpx solid rgba(255, 255, 255, 0.2);
}

.device-header {
  display: flex;
  justify-content: space-between;
  align-items: center;
  margin-bottom: 32rpx;
}

.device-info {
  flex: 1;
}

.device-name {
  font-size: 36rpx;
  font-weight: 700;
  color: #1f2937;
  display: block;
  margin-bottom: 8rpx;
}

.device-status {
  display: flex;
  align-items: center;
  gap: 12rpx;
}

.status-dot {
  font-size: 24rpx;
  margin-right: 8rpx;
}

.status-dot.online {
  color: #10b981;
}

.status-dot.offline {
  color: #ef4444;
}

.status-text {
  font-size: 28rpx;
  color: #6b7280;
}

.connection-status {
  font-size: 24rpx;
  color: #6b7280;
  margin-left: 16rpx;
  padding: 4rpx 12rpx;
  border-radius: 12rpx;
  background: rgba(107, 114, 128, 0.1);
}

.connection-status.connected {
  color: #10b981;
  background: rgba(16, 185, 129, 0.1);
}

.power-switch {
  transform: scale(1.2);
}

.device-stats {
  display: flex;
  align-items: center;
  justify-content: space-around;
  background: rgba(249, 250, 251, 0.8);
  border-radius: 20rpx;
  padding: 24rpx;
}

.stat-item {
  display: flex;
  flex-direction: column;
  align-items: center;
  gap: 8rpx;
}

.stat-label {
  font-size: 24rpx;
  color: #6b7280;
}

.stat-value {
  font-size: 36rpx;
  font-weight: 700;
  color: #1f2937;
}

.stat-divider {
  width: 2rpx;
  height: 60rpx;
  background: #e5e7eb;
}
</style>