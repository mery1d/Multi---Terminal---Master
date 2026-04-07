<template>
  <view class="websocket-test">
    <!-- 页面标题 -->
    <view class="header">
      <text class="title">🔌 WebSocket集成测试</text>
      <text class="subtitle">测试新的WebSocket服务功能</text>
    </view>

    <!-- 连接状态 -->
    <view class="status-card">
      <view class="status-item">
        <text class="label">WebSocket状态:</text>
        <text :class="['value', connectionStatus]">{{ connectionStatusText }}</text>
      </view>
      <view class="status-item">
        <text class="label">认证状态:</text>
        <text :class="['value', authStatus]">{{ authStatusText }}</text>
      </view>
      <view class="status-item">
        <text class="label">订阅设备:</text>
        <text class="value">{{ subscribedDevices.length }} 个</text>
      </view>
    </view>

    <!-- 控制按钮 -->
    <view class="control-section">
      <button 
        class="control-btn primary"
        :disabled="isConnected"
        @tap="connectWebSocket">
        {{ isConnected ? '已连接' : '连接WebSocket' }}
      </button>
      
      <button 
        class="control-btn danger"
        :disabled="!isConnected"
        @tap="disconnectWebSocket">
        断开连接
      </button>
      
      <button 
        class="control-btn"
        :disabled="!isConnected"
        @tap="subscribeUserDevices">
        订阅用户设备
      </button>
    </view>

    <!-- 设备选择 -->
    <view class="device-section">
      <text class="section-title">选择设备测试</text>
      <picker 
        :range="availableDevices" 
        :range-key="'device_name'"
        @change="onDeviceSelect"
        class="device-picker">
        <view class="picker-display">
          <text>{{ selectedDevice ? selectedDevice.device_name : '请选择设备' }}</text>
          <text class="arrow">▼</text>
        </view>
      </picker>
      
      <button 
        class="control-btn small"
        :disabled="!selectedDevice || !isConnected"
        @tap="subscribeDevice">
        订阅设备
      </button>
    </view>

    <!-- 实时数据 -->
    <view class="data-section">
      <text class="section-title">实时数据</text>
      <scroll-view class="data-scroll" scroll-y>
        <view v-for="(item, index) in receivedData" :key="index" class="data-item">
          <text class="timestamp">{{ item.timestamp }}</text>
          <text class="content">{{ item.content }}</text>
        </view>
      </scroll-view>
    </view>

    <!-- 加载状态 -->
    <view v-if="loading" class="loading-overlay">
      <view class="loading-content">
        <text class="loading-text">{{ loadingText }}</text>
      </view>
    </view>
  </view>
</template>

<script>
import websocketService from '@/services/websocket-service.js';
import { getUserDevices } from '@/services/api.js';

export default {
  data() {
    return {
      isConnected: false,
      isAuthenticated: false,
      loading: false,
      loadingText: '',
      availableDevices: [],
      selectedDevice: null,
      subscribedDevices: [],
      receivedData: []
    };
  },

  computed: {
    connectionStatus() {
      return this.isConnected ? 'online' : 'offline';
    },
    connectionStatusText() {
      return this.isConnected ? '已连接' : '未连接';
    },
    authStatus() {
      return this.isAuthenticated ? 'online' : 'offline';
    },
    authStatusText() {
      return this.isAuthenticated ? '已认证' : '未认证';
    }
  },

  async onLoad() {
    await this.loadDevices();
    this.setupWebSocketListeners();
  },

  methods: {
    async loadDevices() {
      try {
        const result = await getUserDevices();
        if (result.success) {
          this.availableDevices = result.devices;
        }
      } catch (error) {
        console.error('加载设备失败:', error);
      }
    },

    setupWebSocketListeners() {
      // 监听连接状态变化
      websocketService.on('connection_status_changed', (status) => {
        this.isConnected = status.connected;
      });

      // 监听认证成功
      websocketService.on('authenticated', () => {
        this.isAuthenticated = true;
        this.addData('认证成功', 'success');
      });

      // 监听设备更新
      websocketService.on('device_update', (data) => {
        const content = `设备 ${data.device_sn} 更新: ${JSON.stringify(data.data)}`;
        this.addData('设备更新', content);
      });

      // 监听订阅确认
      websocketService.on('subscribed', (data) => {
        this.addData('订阅确认', JSON.stringify(data));
      });

      // 监听错误
      websocketService.on('error', (error) => {
        this.addData('错误', error.message || JSON.stringify(error));
      });
    },

    async connectWebSocket() {
      this.loading = true;
      this.loadingText = '连接中...';
      
      try {
        await websocketService.connect();
        this.isConnected = true;
        this.addData('连接成功', 'WebSocket连接已建立');
      } catch (error) {
        this.addData('连接失败', error.message);
        uni.showToast({
          title: '连接失败: ' + error.message,
          icon: 'none'
        });
      } finally {
        this.loading = false;
      }
    },

    disconnectWebSocket() {
      websocketService.disconnect();
      this.isConnected = false;
      this.isAuthenticated = false;
      this.addData('断开连接', 'WebSocket连接已关闭');
    },

    subscribeUserDevices() {
      if (!this.isConnected) {
        uni.showToast({
          title: '请先连接WebSocket',
          icon: 'none'
        });
        return;
      }

      websocketService.subscribeUserDevices();
      this.addData('订阅用户设备', '已订阅所有用户设备');
    },

    onDeviceSelect(e) {
      const index = e.detail.value;
      this.selectedDevice = this.availableDevices[index];
    },

    subscribeDevice() {
      if (!this.selectedDevice || !this.isConnected) {
        uni.showToast({
          title: '请选择设备并确保已连接',
          icon: 'none'
        });
        return;
      }

      websocketService.subscribeDevice(this.selectedDevice.device_sn);
      this.subscribedDevices.push(this.selectedDevice.device_sn);
      this.addData('订阅设备', `已订阅设备: ${this.selectedDevice.device_sn}`);
    },

    addData(type, content) {
      const timestamp = new Date().toLocaleTimeString();
      this.receivedData.unshift({
        timestamp,
        content: `${type}: ${content}`
      });
      
      // 限制显示数量
      if (this.receivedData.length > 50) {
        this.receivedData = this.receivedData.slice(0, 50);
      }
    }
  }
};
</script>

<style lang="scss">
.websocket-test {
  padding: 20rpx;
  background: #f5f5f5;
  min-height: 100vh;
}

.header {
  text-align: center;
  margin-bottom: 40rpx;
  padding: 20rpx;
}

.title {
  font-size: 40rpx;
  font-weight: bold;
  color: #333;
  display: block;
}

.subtitle {
  font-size: 28rpx;
  color: #666;
  margin-top: 10rpx;
}

.status-card {
  background: white;
  border-radius: 20rpx;
  padding: 30rpx;
  margin-bottom: 30rpx;
  box-shadow: 0 4rpx 12rpx rgba(0, 0, 0, 0.1);
}

.status-item {
  display: flex;
  justify-content: space-between;
  align-items: center;
  margin-bottom: 20rpx;
  
  &:last-child {
    margin-bottom: 0;
  }
}

.label {
  font-size: 28rpx;
  color: #666;
}

.value {
  font-size: 28rpx;
  font-weight: bold;
  
  &.online {
    color: #52c41a;
  }
  
  &.offline {
    color: #ff4d4f;
  }
}

.control-section,
.device-section,
.data-section {
  background: white;
  border-radius: 20rpx;
  padding: 30rpx;
  margin-bottom: 30rpx;
  box-shadow: 0 4rpx 12rpx rgba(0, 0, 0, 0.1);
}

.section-title {
  font-size: 32rpx;
  font-weight: bold;
  color: #333;
  margin-bottom: 20rpx;
  display: block;
}

.control-btn {
  width: 100%;
  padding: 20rpx;
  margin-bottom: 20rpx;
  border: none;
  border-radius: 10rpx;
  font-size: 28rpx;
  
  &.primary {
    background: #1890ff;
    color: white;
  }
  
  &.danger {
    background: #ff4d4f;
    color: white;
  }
  
  &.small {
    width: 200rpx;
    margin: 0 auto;
  }
  
  &:disabled {
    opacity: 0.5;
  }
}

.device-picker {
  margin-bottom: 20rpx;
}

.picker-display {
  display: flex;
  justify-content: space-between;
  align-items: center;
  padding: 20rpx;
  border: 1rpx solid #ddd;
  border-radius: 10rpx;
  background: #f9f9f9;
}

.arrow {
  color: #999;
}

.data-scroll {
  max-height: 400rpx;
  border: 1rpx solid #eee;
  border-radius: 10rpx;
  padding: 10rpx;
}

.data-item {
  padding: 10rpx;
  border-bottom: 1rpx solid #eee;
  font-size: 24rpx;
}

.timestamp {
  color: #999;
  font-size: 20rpx;
}

.content {
  color: #333;
  word-break: break-all;
}

.loading-overlay {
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
}

.loading-content {
  background: white;
  padding: 40rpx;
  border-radius: 20rpx;
}

.loading-text {
  font-size: 28rpx;
  color: #333;
}
</style>