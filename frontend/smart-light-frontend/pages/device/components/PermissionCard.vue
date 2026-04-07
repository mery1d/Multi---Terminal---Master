<template>
  <view class="permission-card">
    <text class="card-title">多端控制权限</text>
    <view class="permission-list">
      <view 
        v-for="(user, index) in users" 
        :key="user.id"
        class="permission-item"
      >
        <view class="user-info">
          <view class="user-avatar">
            <text class="avatar-text">{{user.name.charAt(0)}}</text>
          </view>
          <view class="user-details">
            <text class="user-name">{{user.name}}</text>
            <text class="user-device">{{user.device}} · {{user.status}}</text>
          </view>
        </view>
        <switch 
          :checked="user.allowed" 
          @change="handlePermissionChange(user.id, $event)"
          color="#f97316"
        />
      </view>
    </view>
    
    <view class="add-user-btn" @tap="handleAddUser">
      <text class="add-icon">+</text>
      <text class="add-text">添加用户</text>
    </view>
  </view>
</template>

<script setup>
import { defineProps, defineEmits } from 'vue';

// 定义属性
const props = defineProps({
  users: {
    type: Array,
    default: () => []
  }
});

// 定义事件
const emit = defineEmits(['permissionChange', 'showAddUserModal']);

// 处理权限变更
const handlePermissionChange = (userId, e) => {
  emit('permissionChange', userId, e.detail.value);
};

// 显示添加用户弹窗
const handleAddUser = () => {
  emit('showAddUserModal');
};
</script>

<style lang="scss" scoped>
.permission-card {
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

.permission-list {
  .permission-item {
    display: flex;
    justify-content: space-between;
    align-items: center;
    padding: 32rpx 0;
    border-bottom: 1px solid #f3f4f6;
    
    &:last-child {
      border-bottom: none;
    }
    
    .user-info {
      flex: 1;
      display: flex;
      align-items: center;
      
      .user-avatar {
        width: 64rpx;
        height: 64rpx;
        background: #f97316;
        border-radius: 50%;
        display: flex;
        align-items: center;
        justify-content: center;
        margin-right: 24rpx;
        
        .avatar-text {
          color: white;
          font-size: 28rpx;
          font-weight: 600;
        }
      }
      
      .user-details {
        .user-name {
          display: block;
          font-size: 28rpx;
          font-weight: 500;
          color: #111827;
          margin-bottom: 8rpx;
        }
        
        .user-device {
          font-size: 24rpx;
          color: #6b7280;
        }
      }
    }
  }
}

.add-user-btn {
  display: flex;
  align-items: center;
  justify-content: center;
  margin-top: 32rpx;
  padding: 24rpx;
  border: 2rpx dashed #d1d5db;
  border-radius: 12rpx;
  color: #6b7280;
  
  .add-icon {
    font-size: 36rpx;
    margin-right: 16rpx;
  }
  
  .add-text {
    font-size: 28rpx;
  }
}
</style>