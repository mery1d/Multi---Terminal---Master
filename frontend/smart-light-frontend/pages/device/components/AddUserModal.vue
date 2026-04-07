<template>
  <view v-if="visible" class="modal-overlay" @tap="handleClose">
    <view class="modal-content" @tap.stop>
      <view class="modal-header">
        <text class="modal-title">添加用户</text>
        <text class="modal-close" @tap="handleClose">×</text>
      </view>
      <view class="modal-body">
        <input 
          v-model="userName"
          class="modal-input"
          placeholder="请输入用户名"
          @input="handleInput"
        />
        <input 
          v-model="userEmail"
          class="modal-input"
          placeholder="请输入邮箱"
          type="email"
          @input="handleInput"
        />
      </view>
      <view class="modal-footer">
        <button class="modal-btn cancel" @tap="handleClose">取消</button>
        <button class="modal-btn confirm" @tap="handleConfirm">确认</button>
      </view>
    </view>
  </view>
</template>

<script setup>
import { defineProps, defineEmits, ref, watch } from 'vue';

// 定义属性
const props = defineProps({
  visible: {
    type: Boolean,
    default: false
  }
});

// 定义事件
const emit = defineEmits(['close', 'confirm']);

// 响应式数据
const userName = ref('');
const userEmail = ref('');

// 监听visible变化，重置表单
watch(() => props.visible, (newVal) => {
  if (!newVal) {
    // 弹窗关闭时重置表单
    userName.value = '';
    userEmail.value = '';
  }
});

// 处理关闭弹窗
const handleClose = () => {
  emit('close');
};

// 处理确认添加用户
const handleConfirm = () => {
  if (!userName.value || !userEmail.value) {
    // 可以添加自定义提示
    uni.showToast({
      title: '请填写完整信息',
      icon: 'none'
    });
    return;
  }
  
  emit('confirm', {
    name: userName.value,
    email: userEmail.value
  });
  
  // 确认后重置表单
  userName.value = '';
  userEmail.value = '';
};

// 处理输入变化
const handleInput = () => {
  // 可以在这里添加输入验证逻辑
};
</script>

<style lang="scss" scoped>
.modal-overlay {
  position: fixed;
  top: 0;
  left: 0;
  right: 0;
  bottom: 0;
  background: rgba(0, 0, 0, 0.5);
  display: flex;
  align-items: center;
  justify-content: center;
  z-index: 1000;
  
  .modal-content {
    background: white;
    border-radius: 24rpx;
    width: 80%;
    max-width: 600rpx;
    
    .modal-header {
      display: flex;
      justify-content: space-between;
      align-items: center;
      padding: 32rpx;
      border-bottom: 1px solid #f3f4f6;
      
      .modal-title {
        font-size: 32rpx;
        font-weight: 600;
        color: #111827;
      }
      
      .modal-close {
        font-size: 40rpx;
        color: #9ca3af;
      }
    }
    
    .modal-body {
      padding: 32rpx;
      
      .modal-input {
        width: 100%;
        height: 80rpx;
        border: 1px solid #d1d5db;
        border-radius: 12rpx;
        padding: 0 24rpx;
        margin-bottom: 24rpx;
        font-size: 28rpx;
        box-sizing: border-box;
      }
    }
    
    .modal-footer {
      display: flex;
      padding: 0 32rpx 32rpx;
      gap: 24rpx;
      
      .modal-btn {
        flex: 1;
        height: 80rpx;
        border-radius: 12rpx;
        font-size: 28rpx;
        
        &.cancel {
          background: #f3f4f6;
          color: #6b7280;
        }
        
        &.confirm {
          background: #f97316;
          color: white;
        }
      }
    }
  }
}
</style>