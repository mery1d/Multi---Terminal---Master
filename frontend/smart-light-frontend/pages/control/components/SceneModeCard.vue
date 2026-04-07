<template>
  <view class="scene-card">
    <text class="card-title">场景模式</text>
    <view class="scene-grid">
      <button 
        class="scene-btn"
        :class="{ active: sceneMode === 'normal' }"
        @click="handleModeChange('normal')"
        :disabled="!online || !powerOn">
        <text class="scene-icon">💡</text>
        <text class="scene-name">普通模式</text>
      </button>
      <button 
        class="scene-btn"
        :class="{ active: sceneMode === 'breathing' }"
        @click="handleModeChange('breathing')"
        :disabled="!online || !powerOn">
        <text class="scene-icon">🌊</text>
        <text class="scene-name">呼吸模式</text>
      </button>
      <button 
        class="scene-btn"
        :class="{ active: sceneMode === 'rainbow' }"
        @click="handleModeChange('rainbow')"
        :disabled="!online || !powerOn">
        <text class="scene-icon">🌈</text>
        <text class="scene-name">彩虹模式</text>
      </button>
      <button 
        class="scene-btn"
        :class="{ active: sceneMode === 'strobe' }"
        @click="handleModeChange('strobe')"
        :disabled="!online || !powerOn">
        <text class="scene-icon">⚡</text>
        <text class="scene-name">频闪模式</text>
      </button>
    </view>
  </view>
</template>

<script setup>
import { defineProps, defineEmits } from 'vue';

const props = defineProps({
  sceneMode: {
    type: String,
    default: 'normal'
  },
  online: {
    type: Boolean,
    default: true
  },
  powerOn: {
    type: Boolean,
    default: false
  }
});

const emit = defineEmits(['modeChange']);

const handleModeChange = (newMode) => {
  emit('modeChange', newMode);
};
</script>

<style scoped>
.scene-card {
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

.scene-grid {
  display: flex;
  justify-content: space-around;
  align-items: center;
  gap: 20rpx;
}

.scene-btn {
  display: flex;
  flex-direction: column;
  align-items: center;
  justify-content: center;
  width: 160rpx;
  height: 160rpx;
  border-radius: 24rpx;
  background: rgba(249, 250, 251, 0.8);
  border: 2rpx solid transparent;
  transition: all 0.3s ease;
  padding: 0;
  margin: 0;
  font-size: 24rpx;
}

.scene-btn.active {
  background: rgba(255, 107, 53, 0.1);
  border-color: #ff6b35;
}

.scene-btn:disabled {
  opacity: 0.6;
  pointer-events: none;
}

.scene-btn:active {
  transform: scale(0.95);
}

.scene-icon {
  font-size: 40rpx;
  margin-bottom: 8rpx;
}

.scene-name {
  font-size: 22rpx;
  color: #1f2937;
  font-weight: 500;
  line-height: 1.2;
}

/* 响应式设计 */
@media (max-width: 768rpx) {
  .scene-grid {
    flex-wrap: wrap;
    gap: 15rpx;
  }
  
  .scene-btn {
    width: 100rpx;
    height: 100rpx;
    font-size: 20rpx;
  }
  
  .scene-icon {
    font-size: 32rpx;
  }
  
  .scene-name {
    font-size: 16rpx;
  }
}
</style>