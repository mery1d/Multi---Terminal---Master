<template>
  <view class="device-add-card">
    <view class="card-header">
      <text class="card-title">添加新设备</text>
      <text class="card-desc">点击下方按钮开始添加设备</text>
    </view>

    <button class="add-btn" @tap="showAddDeviceModal">
      <uni-icons type="plus" size="20" color="#fff" style="margin-right: 8px;"></uni-icons>
      添加设备
    </button>
  </view>

  <!-- 设备添加模态框 -->
  <view v-if="isModalVisible" class="modal-overlay" @tap.self="closeAddDeviceModal">
    <view class="modal-container">
      <view class="modal-header">
        <text class="modal-title">添加新设备</text>
        <uni-icons type="close" size="20" color="#666" @tap="closeAddDeviceModal" class="close-icon"></uni-icons>
      </view>
      
      <scroll-view class="modal-content" scroll-y>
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
      </scroll-view>
      
      <view class="modal-footer">
        <button class="finish-btn" @tap="closeAddDeviceModal">完成</button>
      </view>
    </view>
  </view>
</template>

<script setup>
import { ref } from 'vue';

// 定义属性
const props = defineProps({
  // 可以根据需要添加props
});

// 定义事件
const emit = defineEmits(['bindSuccess']);

// 响应式数据
const isModalVisible = ref(false);
const isLoading = ref(false);

// 显示设备添加模态框
const showAddDeviceModal = () => {
  isModalVisible.value = true;
};

// 关闭设备添加模态框
const closeAddDeviceModal = () => {
  isModalVisible.value = false;
};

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
      
      // 触发绑定成功事件
      emit('bindSuccess', {
        bind_code,
        expires_in,
        device_name
      });
      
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
.device-add-card {
  background-color: #fff;
  border-radius: 12px;
  padding: 20px;
  margin-bottom: 16px;
  box-shadow: 0 2px 10px rgba(0, 0, 0, 0.05);
  text-align: center;
}

.card-header {
  margin-bottom: 20px;
}

.card-title {
  font-size: 18px;
  font-weight: bold;
  color: #333;
  margin-bottom: 8px;
  display: block;
}

.card-desc {
  font-size: 14px;
  color: #666;
  display: block;
}

.add-btn {
  width: 100%;
  height: 48px;
  background-color: #07c160;
  color: #fff;
  border: none;
  border-radius: 8px;
  font-size: 16px;
  font-weight: 500;
  display: flex;
  align-items: center;
  justify-content: center;
}

/* 模态框样式 */
.modal-overlay {
  position: fixed;
  top: 0;
  left: 0;
  right: 0;
  bottom: 0;
  background-color: rgba(0, 0, 0, 0.5);
  display: flex;
  align-items: center;
  justify-content: center;
  z-index: 9999;
}

.modal-container {
  width: 85%;
  max-height: 80vh;
  background-color: #fff;
  border-radius: 12px;
  display: flex;
  flex-direction: column;
}

.modal-header {
  padding: 20px;
  border-bottom: 1px solid #e5e5e5;
  display: flex;
  justify-content: space-between;
  align-items: center;
}

.modal-title {
  font-size: 18px;
  font-weight: bold;
  color: #333;
}

.close-icon {
  padding: 4px;
}

.modal-content {
  padding: 20px;
  flex: 1;
  overflow-y: auto;
}

.modal-footer {
  padding: 20px;
  border-top: 1px solid #e5e5e5;
}

.finish-btn {
  width: 100%;
  height: 48px;
  background-color: #07c160;
  color: #fff;
  border: none;
  border-radius: 8px;
  font-size: 16px;
  font-weight: 500;
}

/* 指南步骤样式 */
.guide-section {
  margin-bottom: 20px;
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

/* 操作区域样式 */
.action-section {
  margin-top: 20px;
  box-sizing: border-box;
  padding: 0;
}

.generate-btn {
  width: 100%;
  height: 48px;
  background-color: #07c160;
  color: #fff;
  border: none;
  border-radius: 8px;
  font-size: 16px;
  font-weight: 500;
  margin-bottom: 12px;
  box-sizing: border-box;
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