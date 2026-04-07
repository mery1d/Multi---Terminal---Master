<template>
  <view class="websocket-test">
    <view class="header">
      <text class="title">🔌 WebSocket测试中心</text>
      <text class="subtitle">Token认证与设备通信测试</text>
    </view>

    <!-- 登录部分 -->
    <view class="section">
      <view class="section-header">
        <text class="section-title">1. 用户登录</text>
      </view>
      <view class="form-group">
        <text class="label">邮箱:</text>
        <input 
          v-model="loginForm.email" 
          type="text" 
          placeholder="请输入邮箱"
          class="input"
        />
      </view>
      <view class="form-group">
        <text class="label">密码:</text>
        <input 
          v-model="loginForm.password" 
          type="password" 
          placeholder="请输入密码"
          class="input"
        />
      </view>
      <button @click="login" class="btn btn-primary" :disabled="loading">
        {{ loading ? '登录中...' : '邮箱登录获取Token' }}
      </button>
      <view v-if="token" class="token-display">
        <text class="token-label">Token:</text>
        <text class="token-text">{{ token.substring(0, 20) }}...</text>
      </view>
    </view>

    <!-- WebSocket连接 -->
    <view class="section">
      <view class="section-header">
        <text class="section-title">2. WebSocket连接</text>
      </view>
      <view class="button-group">
        <button 
          @click="connectWebSocket" 
          class="btn btn-success"
          :disabled="!token || socketConnected"
        >
          连接WebSocket
        </button>
        <button 
          @click="disconnectWebSocket" 
          class="btn btn-danger"
          :disabled="!socketConnected"
        >
          断开连接
        </button>
      </view>
      <view class="status" :class="connectionStatus.class">
        <text>{{ connectionStatus.text }}</text>
      </view>
    </view>

    <!-- 认证部分 -->
    <view class="section">
      <view class="section-header">
        <text class="section-title">3. WebSocket认证</text>
      </view>
      <button 
        @click="authenticateWithToken" 
        class="btn btn-info"
        :disabled="!socketConnected || authenticated"
      >
        使用Token认证
      </button>
      <view class="status" :class="authStatus.class">
        <text>{{ authStatus.text }}</text>
      </view>
    </view>

    <!-- 设备订阅 -->
    <view class="section">
      <view class="section-header">
        <text class="section-title">4. 设备订阅</text>
      </view>
      <view class="form-group">
        <text class="label">设备SN:</text>
        <input 
          v-model="deviceSN" 
          type="text" 
          placeholder="设备序列号"
          class="input"
        />
      </view>
      <view class="button-group">
        <button 
          @click="subscribeDevice" 
          class="btn btn-warning"
          :disabled="!authenticated || !deviceSN"
        >
          订阅设备
        </button>
        <button 
          @click="subscribeUser" 
          class="btn btn-warning"
          :disabled="!authenticated"
        >
          订阅用户设备
        </button>
      </view>
    </view>

    <!-- 一键测试 -->
    <view class="section">
      <view class="section-header">
        <text class="section-title">🚀 一键测试</text>
      </view>
      <button 
        @click="runFullTest" 
        class="btn btn-success full-test-btn"
        :disabled="runningTest"
      >
        {{ runningTest ? '测试中...' : '一键测试完整流程' }}
      </button>
      <button 
        @click="simulateDeviceData" 
        class="btn btn-secondary"
      >
        模拟设备数据
      </button>

      <view v-if="testProgress" class="progress">
        <text>{{ testProgress }}</text>
      </view>
    </view>

    <!-- 日志显示 -->
    <view class="section">
      <view class="section-header">
        <text class="section-title">📋 运行日志</text>
        <button @click="clearLog" class="btn btn-small">清空</button>
      </view>
      <scroll-view scroll-y class="log-container">
        <view v-for="(log, index) in logs" :key="index" class="log-item" :class="log.type">
          <text class="log-time">{{ log.time }}</text>
          <text class="log-message">{{ log.message }}</text>
        </view>
      </scroll-view>
    </view>
  </view>
</template>

<script>
export default {
  data() {
    return {
      loginForm: {
        email: '306859079@qq.com',
        password: '123456'
      },
      token: null,
      currentUser: null,
      socket: null,
      socketConnected: false,
      authenticated: false,
      deviceSN: 'ESP8266_ECFABCD4FBB2',
      loading: false,
      runningTest: false,
      testProgress: '',
      logs: []
    }
  },

  computed: {
    connectionStatus() {
      if (!this.token) return { text: '请先登录获取Token', class: 'status-warning' }
      if (this.socketConnected) return { text: 'WebSocket已连接', class: 'status-success' }
      return { text: '未连接', class: 'status-error' }
    },
    authStatus() {
      if (!this.socketConnected) return { text: '请先连接WebSocket', class: 'status-warning' }
      if (this.authenticated) return { text: '认证成功', class: 'status-success' }
      return { text: '未认证', class: 'status-error' }
    }
  },

  methods: {
    addLog(message, type = 'info') {
      const time = new Date().toLocaleTimeString()
      this.logs.unshift({ time, message, type })
      if (this.logs.length > 100) {
        this.logs = this.logs.slice(0, 100)
      }
    },

    clearLog() {
      this.logs = []
    },



    async login() {
      if (!this.loginForm.email || !this.loginForm.password) {
        this.addLog('请输入邮箱和密码', 'error')
        return
      }

      this.loading = true
      try {
        this.addLog(`正在登录: ${this.loginForm.email}`)
        
        const response = await uni.request({
          url: 'http://localhost:5000/api/auth/login',
          method: 'POST',
          data: this.loginForm,
          header: {
            'Content-Type': 'application/json'
          }
        })

        const result = response.data
        this.addLog(`登录响应: ${JSON.stringify(result)}`)

        if (result.code === 200) {
          this.token = result.data.token
          this.currentUser = result.data
          
          uni.setStorageSync('token', this.token)
          this.addLog(`登录成功 - 用户ID: ${this.currentUser.user_id}`, 'success')
          this.addLog(`Token已获取，长度: ${this.token.length}`)
        } else {
          this.addLog(`登录失败: ${result.message}`, 'error')
        }
      } catch (error) {
        this.addLog(`登录错误: ${error.errMsg || error}`, 'error')
      } finally {
        this.loading = false
      }
    },

    connectWebSocket() {
      if (!this.token) {
        this.addLog('请先登录获取Token', 'error')
        return
      }

      try {
        this.addLog('正在连接Socket.IO...')
        
        // 使用Socket.IO连接
        const socketUrl = 'http://localhost:5000'
        
        // 动态加载Socket.IO库（兼容H5和APP）
        if (typeof io === 'undefined') {
          // 在H5环境下使用CDN
          const script = document.createElement('script')
          script.src = 'https://cdnjs.cloudflare.com/ajax/libs/socket.io/4.7.5/socket.io.js'
          document.head.appendChild(script)
          
          // 等待库加载完成
          return new Promise((resolve) => {
            script.onload = () => {
              this.createSocketConnection(socketUrl)
              resolve()
            }
            script.onerror = () => {
              this.addLog('Socket.IO库加载失败', 'error')
              resolve()
            }
          })
        } else {
          this.createSocketConnection(socketUrl)
        }
        
      } catch (error) {
        this.addLog(`Socket.IO连接错误: ${error.message}`, 'error')
      }
    },

    createSocketConnection(url) {
      try {
        // 确保Socket.IO库已加载
        if (typeof io === 'undefined') {
          this.addLog('Socket.IO库未加载，尝试加载本地库...', 'warning')
          // 使用本地库
          const script = document.createElement('script')
          script.src = '/static/socket.io.min.js'
          document.head.appendChild(script)
          
          // 等待库加载
          return new Promise((resolve) => {
            script.onload = () => {
              this.createSocketConnection(url)
              resolve()
            }
            script.onerror = () => {
              this.addLog('本地Socket.IO库加载失败', 'error')
              resolve()
            }
          })
        }

        // 创建Socket.IO连接
        this.socket = io(url, {
          transports: ['websocket', 'polling'],
          timeout: 10000,
          forceNew: true,
          reconnection: true,
          reconnectionAttempts: 5,
          reconnectionDelay: 1000,
          query: {
            token: this.token
          }
        })

        // 连接成功
        this.socket.on('connect', () => {
          this.socketConnected = true
          this.addLog('Socket.IO连接成功', 'success')
          
          // 自动认证
          this.socket.emit('authenticate', { token: this.token })
        })

        // 认证成功
        this.socket.on('authenticated', (data) => {
          this.authenticated = true
          this.addLog('Socket.IO认证成功', 'success')
        })

        // 收到用户设备更新 - 这是主要的消息通道
        this.socket.on('user_device_update', (data) => {
          const deviceName = data.device_name || data.device_sn || '未知设备'
          const updateType = data.update_type || '数据更新'
          
          if (data.data && data.data.type === 'sensor_data') {
            const sensors = data.data.sensors || {}
            const temp = sensors.temp || sensors.temperature
            const humi = sensors.humi || sensors.humidity
            const light = sensors.light || sensors.ts || sensors.light_level
            this.addLog(`👤 ${deviceName} - 传感器: 温度 ${temp}°C, 湿度 ${humi}%, 光照 ${light}`, 'success')
          } else if (data.data && data.data.type === 'light_state') {
            const light = data.data.light || {}
            const status = light.isOn ? '开启' : '关闭'
            const brightness = light.brightnessPercent || light.brightness || 0
            const mode = light.mode || 0
            this.addLog(`👤 ${deviceName} - 灯光: ${status}, 亮度 ${brightness}%, 模式 ${mode}`, 'success')
          } else if (data.data && data.data.type === 'screen_state') {
            const screen = data.data.screen || {}
            const active = screen.is_screen_active ? '激活' : '休眠'
            const brightness = screen.brightness || 0
            this.addLog(`👤 ${deviceName} - 屏幕: ${active}, 亮度 ${brightness}%`, 'success')
          } else if (data.data && data.data.type === 'heartbeat') {
            const lastOnline = data.data.last_online || '未知'
            this.addLog(`👤 ${deviceName} - 心跳: 在线 (${lastOnline})`, 'info')
          } else {
            this.addLog(`👤 ${deviceName} - ${updateType}: ${JSON.stringify(data.data)}`, 'success')
          }
        })

        // 收到订阅确认
        this.socket.on('subscribed', (data) => {
          if (data.device_sn) {
            this.addLog(`✅ 设备订阅成功: ${data.device_sn}`, 'success')
          } else if (data.user_id) {
            this.addLog(`✅ 用户订阅成功: 用户 ${data.user_id} 的所有设备`, 'success')
          } else {
            this.addLog(`✅ 订阅成功: ${JSON.stringify(data)}`, 'success')
          }
        })

        // 收到连接响应
        this.socket.on('connect_response', (data) => {
          this.addLog(`🔗 连接响应: ${JSON.stringify(data)}`, 'success')
        })

        // 收到错误信息
        this.socket.on('error', (data) => {
          this.addLog(`❌ 错误: ${JSON.stringify(data)}`, 'error')
        })

        // 连接断开
        this.socket.on('disconnect', (reason) => {
          this.socketConnected = false
          this.authenticated = false
          this.addLog(`Socket.IO断开: ${reason}`, 'warning')
        })

        // 连接错误
        this.socket.on('connect_error', (error) => {
          this.addLog(`Socket.IO连接错误: ${error.message}`, 'error')
        })

        // 连接超时处理
        this.socket.on('connect_timeout', () => {
          this.addLog('Socket.IO连接超时', 'error')
        })

      } catch (error) {
        this.addLog(`创建连接失败: ${error.message}`, 'error')
      }
    },

    disconnectWebSocket() {
      if (this.socket) {
        this.socket.disconnect()
        this.socketConnected = false
        this.authenticated = false
        this.addLog('Socket.IO已手动断开')
      }
    },

    authenticateWithToken() {
      if (!this.socket || !this.socket.connected) {
        this.addLog('请先连接Socket.IO', 'error')
        return
      }

      this.socket.emit('authenticate', { token: this.token })
      this.addLog('发送认证请求...', 'info')
    },

    subscribeDevice() {
      if (!this.socket || !this.socket.connected) {
        this.addLog('请先连接Socket.IO', 'error')
        return
      }

      if (!this.deviceSN) {
        this.addLog('请输入设备SN', 'error')
        return
      }

      this.socket.emit('subscribe_device', { device_sn: this.deviceSN })
      this.addLog(`订阅设备: ${this.deviceSN}`, 'info')
    },

    subscribeUser() {
      if (!this.socket || !this.socket.connected) {
        this.addLog('请先连接Socket.IO', 'error')
        return
      }

      if (!this.currentUser) {
        this.addLog('请先登录', 'error')
        return
      }

      this.socket.emit('subscribe_user', { user_id: this.currentUser.user_id })
      this.addLog(`订阅用户设备: ${this.currentUser.user_id}`, 'info')
    },

    async runFullTest() {
      this.runningTest = true
      this.testProgress = '开始测试...'
      
      try {
        // 1. 登录
        this.testProgress = '1. 正在登录...'
        await this.login()
        
        if (!this.token) {
          throw new Error('登录失败，无法获取token')
        }
        
        // 2. 连接WebSocket
        this.testProgress = '2. 连接WebSocket...'
        this.connectWebSocket()
        
        // 等待连接
        await new Promise((resolve, reject) => {
          const timeout = setTimeout(() => reject(new Error('连接超时')), 5000)
          const checkConnection = () => {
            if (this.socketConnected) {
              clearTimeout(timeout)
              resolve()
            } else {
              setTimeout(checkConnection, 500)
            }
          }
          checkConnection()
        })
        
        // 3. 认证
        this.testProgress = '3. WebSocket认证...'
        this.authenticateWithToken()
        
        // 等待认证
        await new Promise((resolve, reject) => {
          const timeout = setTimeout(() => reject(new Error('认证超时')), 3000)
          const checkAuth = () => {
            if (this.authenticated) {
              clearTimeout(timeout)
              resolve()
            } else {
              setTimeout(checkAuth, 500)
            }
          }
          checkAuth()
        })
        
        // 4. 订阅用户设备
        this.testProgress = '4. 订阅用户设备...'
        this.subscribeUser()
        
        this.testProgress = '✅ 测试完成！所有步骤成功'
        this.addLog('一键测试完成！', 'success')
        
      } catch (error) {
        this.testProgress = `❌ 测试失败: ${error.message}`
        this.addLog(`一键测试失败: ${error.message}`, 'error')
      } finally {
        this.runningTest = false
      }
    },

    simulateDeviceData() {
      const sensorData = {
        device_sn: this.deviceSN || 'ESP8266_ECFABCD4FBB2',
        type: 'sensor_data',
        sensors: {
          temperature: Math.round((20 + Math.random() * 10) * 10) / 10,
          humidity: Math.round((40 + Math.random() * 20) * 10) / 10,
          light_level: Math.round(100 + Math.random() * 500)
        },
        timestamp: new Date().toISOString()
      }
      
      const lightData = {
        device_sn: this.deviceSN || 'ESP8266_ECFABCD4FBB2',
        type: 'light_state',
        light: {
          isOn: Math.random() > 0.5,
          brightnessPercent: Math.round(20 + Math.random() * 80),
          mode: Math.floor(Math.random() * 3) + 1
        },
        timestamp: new Date().toISOString()
      }
      
      this.addLog(`📊 模拟传感器数据: ${JSON.stringify(sensorData.sensors)}`, 'success')
      this.addLog(`💡 模拟灯光状态: ${JSON.stringify(lightData.light)}`, 'success')
    },


  },

  onLoad() {
    // 尝试从本地存储获取token
    const savedToken = uni.getStorageSync('token')
    if (savedToken) {
      this.token = savedToken
      this.addLog('已从本地存储恢复token')
    }
    this.addLog('页面加载完成，准备开始测试')
    
    // H5环境下预加载Socket.IO库
    // #ifdef H5
    if (typeof io === 'undefined') {
      const script = document.createElement('script')
      script.src = 'https://cdnjs.cloudflare.com/ajax/libs/socket.io/4.7.5/socket.io.js'
      document.head.appendChild(script)
    }
    // #endif
  }
}
</script>

<style lang="scss" scoped>
.websocket-test {
  padding: 20rpx;
  background-color: #f5f5f5;
  min-height: 100vh;
}

.header {
  text-align: center;
  margin-bottom: 40rpx;
  
  .title {
    display: block;
    font-size: 40rpx;
    font-weight: bold;
    color: #333;
    margin-bottom: 10rpx;
  }
  
  .subtitle {
    display: block;
    font-size: 28rpx;
    color: #666;
  }
}

.section {
  background: white;
  border-radius: 16rpx;
  padding: 30rpx;
  margin-bottom: 30rpx;
  box-shadow: 0 4rpx 12rpx rgba(0, 0, 0, 0.1);
  
  .section-header {
    display: flex;
    justify-content: space-between;
    align-items: center;
    margin-bottom: 30rpx;
    
    .section-title {
      font-size: 32rpx;
      font-weight: bold;
      color: #333;
    }
  }
}

.form-group {
  margin-bottom: 25rpx;
  
  .label {
    display: block;
    font-size: 28rpx;
    color: #333;
    margin-bottom: 10rpx;
  }
  
  .input {
    width: 100%;
    height: 80rpx;
    border: 2rpx solid #ddd;
    border-radius: 10rpx;
    padding: 0 20rpx;
    font-size: 28rpx;
    background-color: #fafafa;
  }
}

.button-group {
  display: flex;
  gap: 20rpx;
  flex-wrap: wrap;
}

.btn {
  height: 80rpx;
  padding: 0 40rpx;
  border-radius: 40rpx;
  font-size: 28rpx;
  border: none;
  
  &-primary {
    background-color: #007bff;
    color: white;
  }
  
  &-success {
    background-color: #28a745;
    color: white;
  }
  
  &-danger {
    background-color: #dc3545;
    color: white;
  }
  
  &-warning {
    background-color: #ffc107;
    color: black;
  }
  
  &-info {
    background-color: #17a2b8;
    color: white;
  }
  
  &-secondary {
    background-color: #6c757d;
    color: white;
  }
  
  &-small {
    height: 60rpx;
    padding: 0 30rpx;
    font-size: 24rpx;
  }
  
  &:disabled {
    background-color: #ccc;
    opacity: 0.6;
  }
}

.full-test-btn {
  width: 100%;
  margin-bottom: 20rpx;
}

.status {
  padding: 20rpx;
  border-radius: 10rpx;
  margin-top: 20rpx;
  font-size: 28rpx;
  text-align: center;
  
  &-success {
    background-color: #d4edda;
    color: #155724;
    border: 2rpx solid #c3e6cb;
  }
  
  &-error {
    background-color: #f8d7da;
    color: #721c24;
    border: 2rpx solid #f5c6cb;
  }
  
  &-warning {
    background-color: #fff3cd;
    color: #856404;
    border: 2rpx solid #ffeaa7;
  }
  
  &-info {
    background-color: #d1ecf1;
    color: #0c5460;
    border: 2rpx solid #bee5eb;
  }
}

.token-display {
  background-color: #e9ecef;
  padding: 20rpx;
  border-radius: 10rpx;
  margin-top: 20rpx;
  
  .token-label {
    font-weight: bold;
    color: #333;
  }
  
  .token-text {
    font-family: monospace;
    font-size: 24rpx;
    color: #666;
    word-break: break-all;
  }
}

.progress {
  padding: 20rpx;
  background-color: #e9ecef;
  border-radius: 10rpx;
  margin-top: 20rpx;
  text-align: center;
  font-size: 28rpx;
  color: #333;
}

.log-container {
  height: 400rpx;
  background-color: #f8f9fa;
  border: 2rpx solid #dee2e6;
  border-radius: 10rpx;
  padding: 20rpx;
}

.log-item {
  display: flex;
  align-items: flex-start;
  margin-bottom: 15rpx;
  padding: 10rpx;
  border-radius: 8rpx;
  font-size: 24rpx;
  line-height: 1.4;
  
  .log-time {
    color: #666;
    margin-right: 20rpx;
    min-width: 120rpx;
    font-family: monospace;
  }
  
  .log-message {
    flex: 1;
    color: #333;
  }
  
  &.success {
    background-color: #d4edda;
    .log-message { color: #155724; }
  }
  
  &.error {
    background-color: #f8d7da;
    .log-message { color: #721c24; }
  }
  
  &.warning {
    background-color: #fff3cd;
    .log-message { color: #856404; }
  }
  
  &.info {
    background-color: #d1ecf1;
    .log-message { color: #0c5460; }
  }
}
</style>