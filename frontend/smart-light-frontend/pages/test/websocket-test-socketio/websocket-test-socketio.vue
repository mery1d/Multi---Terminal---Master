<template>
  <view class="container">
    <view class="header">
      <text class="title">🔌 Socket.IO测试</text>
      <text class="subtitle">Token认证与设备通信</text>
    </view>

    <!-- 登录部分 -->
    <view class="section">
      <text class="section-title">1. 用户登录</text>
      <view class="form-group">
        <text>邮箱:</text>
        <input v-model="email" type="text" placeholder="请输入邮箱" />
      </view>
      <view class="form-group">
        <text>密码:</text>
        <input v-model="password" type="password" placeholder="请输入密码" />
      </view>
      <button @click="login" :disabled="loading" class="btn btn-primary">{{ loading ? '登录中...' : '邮箱登录获取Token' }}</button>
      <view v-if="token" class="token-display">
        <text>Token: {{ token.substring(0, 20) }}...</text>
      </view>
    </view>

    <!-- Socket.IO连接 -->
    <view class="section">
      <text class="section-title">2. Socket.IO连接</text>
      <button @click="connectSocketIO" :disabled="!token || socketConnected" class="btn btn-success">
        {{ socketConnected ? '已连接' : '连接Socket.IO' }}
      </button>
      <button @click="disconnectSocketIO" :disabled="!socketConnected" class="btn btn-danger">断开连接</button>
      <view class="status" :class="connectionStatusClass">
        {{ connectionStatus }}
      </view>
    </view>

    <!-- 认证测试 -->
    <view class="section">
      <text class="section-title">3. 认证测试</text>
      <button @click="testAuthentication" :disabled="!socketConnected" class="btn btn-info">测试认证</button>
      <button @click="testDeviceSubscription" :disabled="!socketConnected" class="btn btn-warning">测试设备订阅</button>
      <view class="status" :class="authStatusClass">
        {{ authStatus }}
      </view>
    </view>

    <!-- 一键测试 -->
    <view class="section">
      <text class="section-title">🚀 快速测试</text>
      <button @click="runQuickTest" :disabled="quickTestRunning" class="btn btn-success">
        {{ quickTestRunning ? '测试中...' : '快速测试完整流程' }}
      </button>
      <button @click="simulateDeviceData" class="btn btn-secondary">模拟设备数据</button>
      <view v-if="testProgress" class="status">
        {{ testProgress }}
      </view>
    </view>

    <!-- 日志显示 -->
    <view class="section">
      <text class="section-title">📋 运行日志</text>
      <scroll-view scroll-y class="log-container">
        <view v-for="(log, index) in logs" :key="index" class="log-item" :class="'log-' + log.type">
          <text>{{ formatTime(log.time) }}: {{ log.message }}</text>
        </view>
      </scroll-view>
    </view>

    <!-- 设备SN输入 -->
    <view class="section">
      <text class="section-title">📱 设备配置</text>
      <view class="form-group">
        <text>设备SN:</text>
        <input v-model="deviceSN" type="text" placeholder="请输入设备SN" />
      </view>
    </view>
  </view>
</template>

<script>
// 引入Socket.IO客户端库
import io from '@/utils/socket.io.js'

export default {
  data() {
    return {
      email: '306859079@qq.com',
      password: '123456',
      token: uni.getStorageSync('token') || '',
      socket: null,
      socketConnected: false,
      connectionStatus: '未连接',
      authStatus: '未认证',
      deviceSN: 'ESP8266_ECFABCD4FBB2',
      logs: [],
      loading: false,
      quickTestRunning: false,
      testProgress: ''
    }
  },

  computed: {
    connectionStatusClass() {
      return this.socketConnected ? 'success' : 'error'
    },
    authStatusClass() {
      return this.authStatus === '认证成功' ? 'success' : 'error'
    }
  },

  methods: {
    addLog(message, type = 'info') {
      this.logs.unshift({
        message,
        type,
        time: new Date()
      })
      if (this.logs.length > 100) {
        this.logs = this.logs.slice(0, 100)
      }
    },

    formatTime(date) {
      return date.toLocaleTimeString()
    },

    async login() {
      if (!this.email || !this.password) {
        this.addLog('请输入邮箱和密码', 'error')
        return
      }

      this.loading = true
      this.addLog(`正在登录: ${this.email}`)

      try {
        const response = await uni.request({
          url: 'http://localhost:5000/api/auth/login',
          method: 'POST',
          data: {
            email: this.email,
            password: this.password
          }
        })

        const result = response.data
        this.addLog(`登录响应: ${JSON.stringify(result)}`)

        if (result.code === 200) {
          this.token = result.data.token
          uni.setStorageSync('token', this.token)
          this.addLog(`✅ 登录成功 - 用户ID: ${result.data.user_id}`, 'success')
          this.addLog(`🔑 Token已获取，长度: ${this.token.length}`)
        } else {
          this.addLog(`❌ 登录失败: ${result.message}`, 'error')
        }
      } catch (error) {
        this.addLog(`🚨 登录错误: ${error.message || error}`, 'error')
      } finally {
        this.loading = false
      }
    },

    connectSocketIO() {
      if (!this.token) {
        this.addLog('请先登录获取Token', 'error')
        return
      }

      if (this.socket && this.socket.connected) {
        this.addLog('已连接，无需重复连接', 'info')
        return
      }

      this.addLog('正在连接Socket.IO...')

      try {
        this.socket = io('http://localhost:5000', {
          auth: { token: this.token },
          transports: ['websocket', 'polling'],
          timeout: 10000
        })

        this.socket.on('connect', () => {
          this.socketConnected = true
          this.connectionStatus = 'Socket.IO已连接'
          this.addLog('✅ Socket.IO连接成功', 'success')
        })

        this.socket.on('authenticated', (data) => {
          this.authStatus = '认证成功'
          this.addLog('✅ WebSocket认证成功', 'success')
        })

        this.socket.on('device_update', (data) => {
          this.addLog(`📡 收到设备更新: ${JSON.stringify(data)}`, 'info')
        })

        this.socket.on('user_device_update', (data) => {
          this.addLog(`📡 收到用户设备更新: ${JSON.stringify(data)}`, 'info')
        })

        this.socket.on('disconnect', () => {
          this.socketConnected = false
          this.connectionStatus = '已断开'
          this.authStatus = '未认证'
          this.addLog('⚠️ Socket.IO连接断开', 'warning')
        })

        this.socket.on('connect_error', (error) => {
          this.socketConnected = false
          this.connectionStatus = '连接错误'
          this.addLog(`🚨 Socket.IO连接错误: ${error}`, 'error')
        })

      } catch (error) {
        this.addLog(`🚨 Socket.IO连接错误: ${error.message}`, 'error')
      }
    },

    disconnectSocketIO() {
      if (this.socket) {
        this.socket.disconnect()
        this.socket = null
        this.socketConnected = false
        this.connectionStatus = '已断开'
        this.authStatus = '未认证'
        this.addLog('🔌 Socket.IO已手动断开', 'info')
      }
    },

    testAuthentication() {
      if (!this.socket || !this.socket.connected) {
        this.addLog('请先连接Socket.IO', 'error')
        return
      }

      this.socket.emit('authenticate', { token: this.token })
      this.addLog('🔄 发送认证请求...', 'info')
    },

    testDeviceSubscription() {
      if (!this.socket || !this.socket.connected) {
        this.addLog('请先连接Socket.IO', 'error')
        return
      }

      this.socket.emit('subscribe_device', this.deviceSN)
      this.addLog(`📱 订阅设备: ${this.deviceSN}`, 'info')

      this.socket.emit('subscribe_user_devices')
      this.addLog('📱 订阅用户所有设备', 'info')
    },

    async runQuickTest() {
      this.quickTestRunning = true
      this.testProgress = '🚀 开始快速测试...'
      
      try {
        // 1. 登录
        this.testProgress = '1. 正在登录...'
        if (!this.token) {
          await this.login()
        }
        
        if (!this.token) {
          throw new Error('登录失败')
        }
        
        // 2. 连接Socket.IO
        this.testProgress = '2. 连接Socket.IO...'
        this.connectSocketIO()
        
        // 等待连接
        await new Promise((resolve, reject) => {
          const timeout = setTimeout(() => reject(new Error('连接超时')), 5000)
          const checkConnection = () => {
            if (this.socket && this.socket.connected) {
              clearTimeout(timeout)
              resolve()
            } else {
              setTimeout(checkConnection, 500)
            }
          }
          checkConnection()
        })
        
        // 3. 认证
        this.testProgress = '3. 发送认证...'
        this.testAuthentication()
        
        this.testProgress = '✅ 快速测试完成！'
        this.addLog('🎉 快速测试完成！', 'success')
        
      } catch (error) {
        this.testProgress = `❌ 测试失败: ${error.message}`
        this.addLog(`🚨 快速测试失败: ${error.message}`, 'error')
      } finally {
        this.quickTestRunning = false
        setTimeout(() => {
          this.testProgress = ''
        }, 3000)
      }
    },

    simulateDeviceData() {
      const sensorData = {
        device_sn: this.deviceSN,
        type: 'sensor_data',
        sensors: {
          temperature: Math.round((20 + Math.random() * 10) * 10) / 10,
          humidity: Math.round((40 + Math.random() * 20) * 10) / 10,
          light_level: Math.round(100 + Math.random() * 500)
        },
        timestamp: new Date().toISOString()
      }
      
      this.addLog(`📊 模拟传感器数据: ${JSON.stringify(sensorData.sensors)}`, 'success')
    },

    onUnload() {
      // 页面卸载时断开连接
      if (this.socket) {
        this.socket.disconnect()
      }
    }
  }
}
</script>

<style>
.container {
  padding: 20rpx;
  background-color: #f5f5f5;
  min-height: 100vh;
}

.header {
  text-align: center;
  margin-bottom: 40rpx;
  padding: 40rpx 0;
}

.title {
  font-size: 48rpx;
  font-weight: bold;
  color: #333;
  display: block;
}

.subtitle {
  font-size: 28rpx;
  color: #666;
  margin-top: 10rpx;
  display: block;
}

.section {
  background: white;
  border-radius: 20rpx;
  padding: 30rpx;
  margin-bottom: 20rpx;
  box-shadow: 0 4rpx 12rpx rgba(0, 0, 0, 0.1);
}

.section-title {
  font-size: 32rpx;
  font-weight: bold;
  color: #333;
  margin-bottom: 20rpx;
  display: block;
}

.form-group {
  margin-bottom: 20rpx;
}

.form-group text {
  display: block;
  margin-bottom: 10rpx;
  font-size: 28rpx;
  color: #555;
}

input {
  width: 100%;
  padding: 20rpx;
  border: 2rpx solid #ddd;
  border-radius: 10rpx;
  font-size: 28rpx;
}

.btn {
  padding: 20rpx 40rpx;
  border-radius: 10rpx;
  font-size: 28rpx;
  margin-right: 20rpx;
  margin-bottom: 20rpx;
  border: none;
  color: white;
}

.btn-primary { background-color: #007aff; }
.btn-success { background-color: #4cd964; }
.btn-danger { background-color: #ff3b30; }
.btn-info { background-color: #5ac8fa; }
.btn-warning { background-color: #ff9500; }
.btn-secondary { background-color: #8e8e93; }

.btn:disabled {
  opacity: 0.6;
}

.status {
  padding: 20rpx;
  border-radius: 10rpx;
  margin: 20rpx 0;
  font-size: 28rpx;
}

.status.success { background-color: #d4edda; color: #155724; }
.status.error { background-color: #f8d7da; color: #721c24; }
.status.warning { background-color: #fff3cd; color: #856404; }

.token-display {
  background-color: #f8f9fa;
  padding: 20rpx;
  border-radius: 10rpx;
  margin-top: 20rpx;
  font-size: 24rpx;
  word-break: break-all;
}

.log-container {
  background-color: #1e1e1e;
  color: white;
  padding: 20rpx;
  border-radius: 10rpx;
  max-height: 400rpx;
  font-size: 24rpx;
  line-height: 1.4;
}

.log-item {
  margin-bottom: 10rpx;
  padding: 10rpx;
  border-radius: 5rpx;
}

.log-success { color: #28a745; }
.log-error { color: #dc3545; }
.log-info { color: #17a2b8; }
.log-warning { color: #ffc107; }
</style>