<template>
  <view class="device-info-card">
    <view class="device-header">
      <view class="device-basic">
        <text class="device-name">{{deviceName || '客厅主灯'}}</text>
        <text class="device-status" :class="online ? 'online' : 'offline'">
          {{online ? '在线' : '离线'}}
        </text>
      </view>
      <view class="device-icon">
        <text class="icon">💡</text>
      </view>
    </view>
    
    <view class="device-details">
      <view class="detail-item">
        <text class="detail-label">设备型号</text>
        <text class="detail-value">{{deviceModel}}</text>
      </view>
      <view class="detail-item">
        <text class="detail-label">固件版本</text>
        <text class="detail-value">{{firmwareVersion}}</text>
      </view>
      <view class="detail-item">
        <text class="detail-label">MAC地址</text>
        <text class="detail-value">{{macAddress}}</text>
      </view>
      <view class="detail-item">
        <text class="detail-label">IP地址</text>
        <text class="detail-value">{{ipAddress}}</text>
      </view>
    </view>
    
    <view class="device-name-edit">
      <text class="edit-label">设备名称</text>
      <view class="edit-input-group">
        <input 
          :value="deviceName"
          @input="updateDeviceName"
          class="edit-input"
          placeholder="请输入设备名称"
          :disabled="!isEditingName"
        />
        <view class="edit-btn" @tap="handleEditName">
          <text class="edit-icon">{{isEditingName ? '✓' : '✏️'}}</text>
        </view>
      </view>
    </view>
  </view>
</template>

<script setup>
import { defineProps, defineEmits } from 'vue';

// 定义属性
const props = defineProps({
  deviceName: {
    type: String,
    default: '客厅主灯'
  },
  deviceModel: {
    type: String,
    default: ''
  },
  firmwareVersion: {
    type: String,
    default: ''
  },
  macAddress: {
    type: String,
    default: ''
  },
  ipAddress: {
    type: String,
    default: ''
  },
  online: {
    type: Boolean,
    default: true
  },
  isEditingName: {
    type: Boolean,
    default: false
  }
});

// 定义事件
const emit = defineEmits(['toggleEditName', 'update:deviceName']);

// 处理名称编辑
const handleEditName = () => {
  emit('toggleEditName');
};

// 更新设备名称
const updateDeviceName = (e) => {
  emit('update:deviceName', e.target.value);
};
</script>

<style lang="scss" scoped>
.device-info-card {
  background: white;
  border-radius: 24rpx;
  padding: 32rpx;
  margin-bottom: 32rpx;
  box-shadow: 0 2px 8px rgba(0, 0, 0, 0.05);
  width: 100%;
  box-sizing: border-box;
}

.device-header {
  display: flex;
  justify-content: space-between;
  align-items: center;
  margin-bottom: 32rpx;
  
  .device-basic {
    .device-name {
      display: block;
      font-size: 36rpx;
      font-weight: 600;
      color: #111827;
    }
    
    .device-status {
      display: block;
      font-size: 28rpx;
      margin-top: 8rpx;
      
      &.online {
        color: #10b981;
      }
      
      &.offline {
        color: #9ca3af;
      }
    }
  }
  
  .device-icon {
    .icon {
      font-size: 64rpx;
    }
  }
}

.device-details {
  display: grid;
  grid-template-columns: 1fr 1fr;
  gap: 32rpx;
  margin-bottom: 32rpx;
  
  .detail-item {
    .detail-label {
      display: block;
      font-size: 24rpx;
      color: #6b7280;
      margin-bottom: 8rpx;
    }
    
    .detail-value {
      font-size: 28rpx;
      font-weight: 500;
      color: #111827;
    }
  }
}

.device-name-edit {
  .edit-label {
    display: block;
    font-size: 28rpx;
    font-weight: 500;
    color: #111827;
    margin-bottom: 16rpx;
  }
  
  .edit-input-group {
    display: flex;
    align-items: center;
    
    .edit-input {
      flex: 1;
      height: 80rpx;
      border: 1px solid #d1d5db;
      border-radius: 12rpx;
      padding: 0 24rpx;
      font-size: 28rpx;
      
      &:disabled {
        background: #f9fafb;
      }
    }
    
    .edit-btn {
      margin-left: 16rpx;
      width: 80rpx;
      height: 80rpx;
      background: #f97316;
      color: white;
      border-radius: 12rpx;
      display: flex;
      align-items: center;
      justify-content: center;
      
      .edit-icon {
        font-size: 32rpx;
      }
    }
  }
}
</style>