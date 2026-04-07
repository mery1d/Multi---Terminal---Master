<template>
  <view class="settings-card">
    <text class="card-title">设备设置</text>
    <view class="setting-list">
      <view class="setting-item">
        <view class="setting-info">
          <text class="setting-name">显示屏亮度自动调节</text>
          <text class="setting-desc">根据环境光线自动调节屏幕亮度</text>
        </view>
        <switch 
          :checked="autoBrightness" 
          @change="handleAutoBrightnessChange"
          color="#f97316"
        />
      </view>
      
      <view class="setting-item">
        <view class="setting-info">
          <text class="setting-name">夜间模式</text>
          <text class="setting-desc">降低屏幕亮度，减少蓝光</text>
        </view>
        <switch 
          :checked="nightMode" 
          @change="handleNightModeChange"
          color="#f97316"
        />
      </view>
      
      <view class="setting-item">
        <view class="setting-info">
          <text class="setting-name">定时开关</text>
          <text class="setting-desc">设置定时开关机时间</text>
        </view>
        <view class="setting-arrow" @tap="goToTimerSettings">
          <text class="arrow">›</text>
        </view>
      </view>
    </view>
  </view>
</template>

<script setup>
import { defineProps, defineEmits } from 'vue';

// 定义属性
const props = defineProps({
  autoBrightness: {
    type: Boolean,
    default: true
  },
  nightMode: {
    type: Boolean,
    default: false
  }
});

// 定义事件
const emit = defineEmits(['autoBrightnessChange', 'nightModeChange', 'goToTimerSettings']);

// 处理自动亮度变化
const handleAutoBrightnessChange = (e) => {
  emit('autoBrightnessChange', e.detail.value);
};

// 处理夜间模式变化
const handleNightModeChange = (e) => {
  emit('nightModeChange', e.detail.value);
};

// 跳转到定时设置
const goToTimerSettings = () => {
  emit('goToTimerSettings');
};
</script>

<style lang="scss" scoped>
.settings-card {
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

.setting-list {
  .setting-item {
    display: flex;
    justify-content: space-between;
    align-items: center;
    padding: 32rpx 0;
    border-bottom: 1px solid #f3f4f6;
    
    &:last-child {
      border-bottom: none;
    }
    
    .setting-info {
      flex: 1;
      
      .setting-name {
        display: block;
        font-size: 28rpx;
        font-weight: 500;
        color: #111827;
        margin-bottom: 8rpx;
      }
      
      .setting-desc {
        font-size: 24rpx;
        color: #6b7280;
      }
    }
    
    .setting-arrow {
      .arrow {
        font-size: 36rpx;
        color: #9ca3af;
      }
    }
  }
}
</style>