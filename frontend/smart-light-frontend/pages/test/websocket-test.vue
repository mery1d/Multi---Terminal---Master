<template>
  <view class="test-container">
    <view class="card">
      <text class="title">WebSocket连接测试</text>
      
      <view class="status-section">
        <text class="label">连接状态:</text>
        <text :class="['status', connectionStatus]">{{ connectionStatusText }}</text>
      </view>
      
      <view class="button-group">
        <button @click="connectWebSocket" :disabled="isConnected" class="btn primary">
          连接WebSocket
        </button>
        <button @click="disconnectWebSocket" :disabled="!isConnected" class="btn danger">
          断开连接
        </button>
        <button @click="testDeviceUpdate" :disabled="!isConnected" class="btn secondary">
          测试设备更新
        </button>
      </view>
      
      <view class="messages">
        <text class="label">接收到的消息:</text>
        <scroll-view class="message-list" scroll-y>
          <view v-for="(msg, index) in messages" :key="index" class="message-item">
            <text class="time">{{ msg.time }}</text>
            <text class="content">{{ msg.content }}</text>
          </view>
        </scroll-view>
      </view>
    </view>
  </view>
</template>

<script>
import websocketService from '@/utils/websocket.js'

export default {
  data() {
    return {
      isConnected: false,
      messages: [],
      deviceSn: null,
      userId: null
    }
  },
  
  computed: {
    connectionStatus() {
      return this.isConnected ? 'connected' : 'disconnected'
    },
    connectionStatusText() {
      return this.isConnected ? '已连接' : '未连接'
    }
  },
  
  onShow() {
    this.checkLogin()
    this.setupWebSocketListeners()
  },
  
  onUnload() {
    this.cleanup()
  },
  
  methods: {
    checkLogin() {
      const userInfo = uni.getStorageSync('userInfo')
      if (!userInfo || !userInfo.token) {
        uni.showToast({
          title: '请先登录',
          icon: 'none'
        })
        setTimeout(() => {
          uni.reLaunch({ url: '/pages/login/login' })
        }, 1500)
        return false
      }
      
      this.userId = userInfo.id
      return true
    },
    
    setupWebSocketListeners() {
      // 监听连接状态变化
      websocketService.on('connect', () => {
        this.isConnected = true
        this.addMessage('WebSocket连接成功')
      })
      
      websocketService.on('disconnect', () => {
        this.isConnected = false
        this.addMessage('WebSocket连接断开')
      })
      
      websocketService.on('device_update', (data) => {
        this.addMessage(`设备更新: ${JSON.stringify(data)}`)
      })
      
      websocketService.on('sensor_data', (data) => {
        this.addMessage(`传感器数据: ${JSON.stringify(data)}`)
      })
      
      websocketService.on('device_online', (data) => {
        this.addMessage(`设备上线: ${JSON.stringify(data)}`)
      })
      
      websocketService.on('device_offline', (data) => {
        this.addMessage(`设备离线: ${JSON.stringify(data)}`)
      })
    },
    
    async connectWebSocket() {
      try {
        await websocketService.connect()
        this.isConnected = true
        
        // 获取设备信息并订阅
        await this.getDeviceInfo()
        
        uni.showToast({
          title: 'WebSocket连接成功',
          icon: 'success'
        })
      } catch (error) {
        console.error('WebSocket连接失败:', error)
        uni.showToast({
          title: '连接失败: ' + error.message,
          icon: 'none'
        })
      }
    },
    
    disconnectWebSocket() {
      websocketService.disconnect()
      this.isConnected = false
      this.addMessage('手动断开连接')
    },
    
    async getDeviceInfo() {
      try {
        const response = await this.$request({
          url: '/api/devices',
          method: 'GET'
        })
        
        if (response.code === 200 && response.data && response.data.length > 0) {
          const device = response.data[0]
          this.deviceSn = device.device_sn
          
          // 订阅设备更新
          if (this.deviceSn) {
            websocketService.subscribeDevice(this.deviceSn)
            this.addMessage(`已订阅设备: ${this.deviceSn}`)
          }
          
          // 订阅用户更新
          if (this.userId) {
            websocketService.subscribeUser(this.userId)
            this.addMessage(`已订阅用户: ${this.userId}`)
          }
        }
      } catch (error) {
        console.error('获取设备信息失败:', error)
      }
    },
    
    testDeviceUpdate() {
      if (!this.isConnected) {
        uni.showToast({
          title: '请先连接WebSocket',
          icon: 'none'
        })
        return
      }
      
      // 模拟发送控制命令
      this.$request({
        url: '/api/device/light/control',
        method: 'POST',
        data: {
          device_sn: this.deviceSn,
          Light_state: 1,
          BrightnessPercent: 80
        }
      })
      
      this.addMessage('已发送控制命令，等待WebSocket推送...')
    },
    
    addMessage(content) {
      const time = new Date().toLocaleTimeString()
      this.messages.unshift({
        time,
        content
      })
      
      // 限制消息数量
      if (this.messages.length > 50) {
        this.messages = this.messages.slice(0, 50)
      }
    },
    
    cleanup() {
      // 清理监听器
      websocketService.messageHandlers.clear()
    }
  }
}
</script>

<style lang="scss">
.test-container {
  padding: 20px;
  background-color: #f5f5f5;
  min-height: 100vh;
}

.card {
  background: #fff;
  border-radius: 12px;
  padding: 20px;
  box-shadow: 0 2px 8px rgba(0, 0, 0, 0.1);
}

.title {
  font-size: 20px;
  font-weight: bold;
  margin-bottom: 20px;
  display: block;
}

.status-section {
  margin-bottom: 20px;
  display: flex;
  align-items: center;
  gap: 10px;
}

.label {
  font-size: 16px;
  color: #666;
}

.status {
  font-size: 16px;
  font-weight: bold;
  padding: 4px 12px;
  border-radius: 16px;
  
  &.connected {
    background-color: #e6f7ff;
    color: #1890ff;
  }
  
  &.disconnected {
    background-color: #fff2e8;
    color: #fa8c16;
  }
}

.button-group {
  display: flex;
  gap: 10px;
  margin-bottom: 20px;
  flex-wrap: wrap;
}

.btn {
  padding: 10px 20px;
  border-radius: 6px;
  border: none;
  font-size: 14px;
  cursor: pointer;
  transition: all 0.3s;
  
  &:disabled {
    opacity: 0.5;
    cursor: not-allowed;
  }
  
  &.primary {
    background-color: #1890ff;
    color: white;
    
    &:hover:not(:disabled) {
      background-color: #40a9ff;
    }
  }
  
  &.danger {
    background-color: #ff4d4f;
    color: white;
    
    &:hover:not(:disabled) {
      background-color: #ff7875;
    }
  }
  
  &.secondary {
    background-color: #52c41a;
    color: white;
    
    &:hover:not(:disabled) {
      background-color: #73d13d;
    }
  }
}

.messages {
  margin-top: 20px;
}

.message-list {
  max-height: 300px;
  border: 1px solid #e8e8e8;
  border-radius: 6px;
  padding: 10px;
  background-color: #fafafa;
}

.message-item {
  padding: 8px 0;
  border-bottom: 1px solid #f0f0f0;
  
  &:last-child {
    border-bottom: none;
  }
}

.time {
  font-size: 12px;
  color: #999;
  margin-right: 10px;
}

.content {
  font-size: 14px;
  color: #333;
}
</style>