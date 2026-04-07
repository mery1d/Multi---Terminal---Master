<template>
  <view class="device-add-page">
    <view class="header">
      <text class="title">添加新设备</text>
    </view>
    
    <view class="content">
      <view class="guide-section">
        <view class="guide-step">
          <view class="step-number">1</view>
          <view class="step-content">
            <text class="step-title">确保设备处于配网模式</text>
            <text class="step-desc">请按照设备说明书，将设备置于配网状态</text>
          </view>
        </view>
        
        <view class="guide-step">
          <view class="step-number">2</view>
          <view class="step-content">
            <text class="step-title">生成绑定码</text>
            <text class="step-desc">点击下方按钮生成设备绑定码</text>
          </view>
        </view>
        
        <view class="guide-step">
          <view class="step-number">3</view>
          <view class="step-content">
            <text class="step-title">在设备上输入绑定码</text>
            <text class="step-desc">使用设备的按键或显示界面输入绑定码</text>
          </view>
        </view>
      </view>
      
      <view class="action-section">
        <button class="generate-btn" @tap="generateBindCode" :disabled="isLoading">
          {{ isLoading ? '生成中...' : '生成绑定码' }}
        </button>
        
        <text class="hint-text">生成的绑定码将在一定时间后过期，请尽快使用</text>
      </view>
    </view>
  </view>
</template>

<script setup>
import { ref } from 'vue';

// 响应式数据
const isLoading = ref(false);

// 生成绑定码
const generateBindCode = async () => {
  isLoading.value = true;
  
  try {
    // 调用设备绑定接口（不需要提交数据）
    const response = await uni.request({
      url: '/api/device/bind',
      method: 'POST',
      header: {
        'Authorization': `Bearer ${uni.getStorageSync('token')}`,
        'content-type': 'application/json'
      },
      // 不需要提交device_name
      data: {}
    });

    if (response.statusCode === 200 && response.data.code === 200) {
      const { bind_code, expires_in, device_name } = response.data.data;
      
      // 显示绑定码弹窗
      showBindCodeModal(bind_code, expires_in, device_name);
    } else {
      uni.showToast({
        title: response.data.message || '生成绑定码失败',
        icon: 'none'
      });
    }
  } catch (error) {
    console.error('生成绑定码错误:', error);
    uni.showToast({
      title: '网络错误，请重试',
      icon: 'none'
    });
  } finally {
    isLoading.value = false;
  }
};

// 显示绑定码弹窗
const showBindCodeModal = (bind_code, expires_in, device_name) => {
  // 创建弹窗内容
  const modalContent = `
    <view style="padding: 20px;">
      <view style="text-align: center; margin-bottom: 20px;">
        <text style="font-size: 24px; font-weight: bold; color: #333; letter-spacing: 2px;">${bind_code}</text>
      </view>
      <view style="text-align: center; margin-bottom: 15px;">
        <text style="font-size: 12px; color: #999;">有效期：${expires_in}秒</text>
      </view>
      <view style="text-align: left; margin-bottom: 15px;">
        <text style="font-size: 14px; color: #666;">设备名称</text>
        <text style="font-size: 16px; color: #333;">${device_name}</text>
      </view>
      <view style="text-align: left;">
        <text style="font-size: 12px; color: #666;">请在设备上输入上方的绑定码以完成绑定</text>
      </view>
    </view>
  `;
  
  // 使用uni-app的showModal显示绑定码
  uni.showModal({
    title: '设备绑定码',
    content: modalContent,
    showCancel: false,
    confirmText: '我知道了',
    success: (res) => {
      if (res.confirm) {
        // 用户点击确定后的逻辑
        console.log('用户已查看绑定码');
      }
    }
  });
};
</script>

<style scoped>
.device-add-page {
  min-height: 100vh;
  background-color: #f5f5f5;
}

.header {
  padding: 20px;
  background-color: #ffffff;
  text-align: center;
  border-bottom: 1px solid #e5e5e5;
}

.title {
  font-size: 18px;
  font-weight: bold;
  color: #333;
}

.content {
  padding: 20px;
}

.guide-section {
  background-color: #ffffff;
  border-radius: 12px;
  padding: 20px;
  margin-bottom: 20px;
  box-shadow: 0 2px 10px rgba(0, 0, 0, 0.05);
}

.guide-step {
  display: flex;
  align-items: flex-start;
  margin-bottom: 20px;
}

.guide-step:last-child {
  margin-bottom: 0;
}

.step-number {
  width: 32px;
  height: 32px;
  background-color: #07c160;
  color: #ffffff;
  border-radius: 50%;
  display: flex;
  align-items: center;
  justify-content: center;
  font-weight: bold;
  margin-right: 16px;
  flex-shrink: 0;
}

.step-content {
  flex: 1;
}

.step-title {
  font-size: 16px;
  font-weight: 500;
  color: #333;
  display: block;
  margin-bottom: 4px;
}

.step-desc {
  font-size: 14px;
  color: #666;
  line-height: 1.5;
}

.action-section {
  background-color: #ffffff;
  border-radius: 12px;
  padding: 20px;
  box-shadow: 0 2px 10px rgba(0, 0, 0, 0.05);
}

.generate-btn {
  width: 100%;
  height: 48px;
  background-color: #07c160;
  color: #ffffff;
  border: none;
  border-radius: 8px;
  font-size: 16px;
  font-weight: 500;
  margin-bottom: 12px;
}

.generate-btn[disabled] {
  background-color: #ccc;
}

.hint-text {
  font-size: 12px;
  color: #999;
  text-align: center;
  display: block;
}
</style>