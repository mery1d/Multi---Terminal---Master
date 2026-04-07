<template>
  <view class="tab-test">
    <view class="test-section">
      <text class="test-title">底部导航栏测试</text>
      <text class="test-desc">点击下方按钮测试跳转到设备控制页</text>
    </view>
    
    <view class="nav-buttons">
      <button class="nav-btn" @click="navigateToDevice">
        <text class="btn-icon">💡</text>
        <text class="btn-text">跳转到设备控制</text>
      </button>
    </view>
    
    <view class="info-section">
      <text class="info-text">底部导航栏配置：</text>
      <text class="info-item">设备标签页路径: pages/device/control</text>
      <text class="info-item">图标文件: static/tab-device.png</text>
      <text class="info-item">选中图标: static/tab-device-active.png</text>
    </view>
  </view>
</template>

<script>
export default {
  data() {
    return {}
  },
  
  methods: {
    navigateToDevice() {
      uni.switchTab({
        url: '/pages/device/control'
      })
    }
  }
}
</script>

<style lang="scss" scoped>
.tab-test {
  min-height: 100vh;
  background: linear-gradient(135deg, #f5f7fa 0%, #c3cfe2 100%);
  padding: 40rpx;
}

.test-section {
  text-align: center;
  margin-bottom: 60rpx;
}

.test-title {
  font-size: 36rpx;
  font-weight: 700;
  color: #1a1a1a;
  margin-bottom: 20rpx;
}

.test-desc {
  font-size: 28rpx;
  color: #6b7280;
}

.nav-buttons {
  margin-bottom: 60rpx;
}

.nav-btn {
  display: flex;
  flex-direction: column;
  align-items: center;
  justify-content: center;
  width: 200rpx;
  height: 200rpx;
  background: #fff;
  border-radius: 24rpx;
  box-shadow: 0 8rpx 32rpx rgba(0, 0, 0, 0.1);
  margin: 0 auto;
  transition: all 0.3s ease;
  
  &:active {
    transform: scale(0.95);
  }
}

.btn-icon {
  font-size: 48rpx;
  margin-bottom: 10rpx;
}

.btn-text {
  font-size: 24rpx;
  color: #4b5563;
}

.info-section {
  background: #fff;
  border-radius: 24rpx;
  padding: 40rpx;
  box-shadow: 0 8rpx 32rpx rgba(0, 0, 0, 0.1);
}

.info-text {
  font-size: 32rpx;
  font-weight: 600;
  color: #1a1a1a;
  margin-bottom: 20rpx;
  display: block;
}

.info-item {
  display: block;
  font-size: 26rpx;
  color: #6b7280;
  margin-bottom: 10rpx;
}
</style>