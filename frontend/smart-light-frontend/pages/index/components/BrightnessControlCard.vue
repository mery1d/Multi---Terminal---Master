<template>
  <view class="control-card">
    <text class="card-title">亮度调节</text>
    
    <!-- 台灯亮度 -->
    <view class="slider-control">
      <view class="slider-header">
        <text class="slider-label">台灯亮度</text>
        <!-- <text class="slider-value">{{ deskLight }}%</text> -->
      </view>
      <slider 
        min="0" max="100" 
        :value="deskLight" 
        @change="handleDeskLightChange"
        activeColor="#FF6B35" 
        backgroundColor="#E5E7EB"
        block-color="#FF6B35"
        block-size="24"
        show-value
        :disabled="!online || !powerOn">
      </slider>
    </view>
    
    <!-- 屏幕亮度 -->
    <view class="slider-control">
      <view class="slider-header">
        <text class="slider-label">屏幕亮度</text>
        <!-- <text class="slider-value">{{ screenLight }}%</text> -->
      </view>
      <slider 
        min="0" max="100" 
        :value="screenLight" 
        @change="handleScreenLightChange"
        activeColor="#3B82F6" 
        backgroundColor="#E5E7EB"
        block-color="#3B82F6"
        block-size="24"
        show-value
        :disabled="!online">
      </slider>
    </view>
  </view>
</template>

<script setup>
const props = defineProps({
  online: {
    type: Boolean,
    default: false
  },
  powerOn: {
    type: Boolean,
    default: false
  },
  deskLight: {
    type: Number,
    default: 50
  },
  screenLight: {
    type: Number,
    default: 70
  }
});

const emit = defineEmits(['desk-light-change', 'screen-light-change']);

const handleDeskLightChange = (e) => {
  emit('desk-light-change', e.detail.value);
};

const handleScreenLightChange = (e) => {
  emit('screen-light-change', e.detail.value);
};
</script>

<style lang="scss" scoped>
.control-card {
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

.slider-control {
  margin-bottom: 32rpx;
}

.slider-control:last-child {
  margin-bottom: 0;
}

.slider-header {
  display: flex;
  justify-content: space-between;
  align-items: center;
  margin-bottom: 24rpx;
}

.slider-label {
  font-size: 32rpx;
  font-weight: 600;
  color: #1f2937;
}

.slider-value {
  font-size: 28rpx;
  color: #6b7280;
  font-weight: 500;
}

/* 调整滑动条粗细并修复滑块位置 */
::v-deep .uni-slider-handle-wrapper {
  height: 16rpx !important;
  border-radius: 4rpx;
  margin-top: 0 !important;
}

::v-deep .uni-slider-track {
  height: 16rpx !important;
  border-radius: 4rpx;
  margin-top: 0 !important;
}

::v-deep .uni-slider-thumb {
  width: 42rpx !important;
  height: 42rpx !important;
  margin-top: -21rpx !important; /* 关键：让滑块垂直居中 */
}
</style>