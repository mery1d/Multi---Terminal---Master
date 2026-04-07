<template>
  <view class="native-ws-test">
    <view class="container">
      <view class="header">
        <text class="title">🔌 原生WebSocket测试中心</text>
        <text class="subtitle">原生WebSocket通信测试</text>
      </view>

      <!-- 服务器地址配置 -->
      <view class="section">
        <text class="section-title">📡 服务器配置</text>
        <view class="form-group">
          <text class="label">服务器地址:</text>
          <input type="text" v-model="serverConfig.host" placeholder="服务器IP地址" class="input" />
        </view>
        <view class="form-group">
          <text class="label">端口:</text>
          <input type="number" v-model="serverConfig.port" placeholder="端口号" class="input" />
        </view>
        <view class="button-group">
          <button class="btn btn-info" @click="setLocalServer">使用本地服务器 (127.0.0.1)</button>
          <button class="btn btn-info" @click="setNetworkServer">使用网络服务器 (192.168.1.8)</button>
        </view>
        <view class="status" :class="serverConfig.host === '127.0.0.1' ? 'info' : 'success'">
          当前: {{ serverConfig.host }}:{{ serverConfig.port }}
        </view>
      </view>

      <!-- 登录部分 -->
      <view class="section">
        <text class="section-title">1. 用户登录</text>
        <view class="form-group">
          <text class="label">邮箱:</text>
          <input type="email" v-model="email" placeholder="请输入邮箱" class="input" />
        </view>
        <view class="form-group">
          <text class="label">密码:</text>
          <input type="password" v-model="password" placeholder="请输入密码" class="input" />
        </view>
        <button class="btn btn-primary" @click="login">邮箱登录获取Token</button>
        <view v-if="token" class="token-display">
          <text class="token-label">Token:</text>
          <text class="token-text">{{ token.substring(0, 50) }}...</text>
        </view>
      </view>

      <!-- WebSocket连接 -->
      <view class="section">
        <text class="section-title">2. WebSocket连接</text>
        <view class="button-group">
          <button class="btn btn-success" @click="connectWebSocket" :disabled="!token || socketConnected">连接原生WebSocket</button>
          <button class="btn btn-danger" @click="disconnectWebSocket" :disabled="!socketConnected">断开连接</button>
        </view>
        <view class="status" :class="socketConnected ? 'success' : 'error'">
          {{ socketConnected ? 'WebSocket已连接' : '未连接' }}
        </view>
      </view>

      <!-- 认证部分 -->
      <view class="section">
        <text class="section-title">3. WebSocket认证</text>
        <button class="btn btn-warning" @click="authenticateWithToken" :disabled="!socketConnected || authenticated">使用Token认证</button>
        <view class="status" :class="authenticated ? 'success' : 'error'">
          {{ authenticated ? '认证成功' : '未认证' }}
        </view>
      </view>

      <!-- 设备订阅 -->
      <view class="section">
        <text class="section-title">4. 设备订阅</text>
        <view class="form-group">
          <text class="label">设备SN:</text>
          <input type="text" v-model="deviceSN" placeholder="设备序列号" class="input" />
        </view>
        <view class="button-group">
          <button class="btn btn-info" @click="subscribeDevice" :disabled="!authenticated || !deviceSN">订阅设备</button>
          <button class="btn btn-info" @click="subscribeUser" :disabled="!authenticated">订阅用户设备</button>
        </view>
      </view>

      <!-- 一键测试 -->
      <view class="section">
        <text class="section-title">🚀 一键测试</text>
        <button class="btn btn-success" @click="runFullTest" :loading="testing">一键测试完整流程</button>
        <button class="btn btn-secondary" @click="simulateDeviceData">模拟设备数据</button>
        <view v-if="testing" class="progress">
          {{ testProgress }}
        </view>
      </view>

      <!-- 日志显示 -->
      <view class="section">
        <text class="section-title">📋 运行日志</text>
        <button class="btn btn-small" @click="clearLog">清空日志</button>
        <scroll-view scroll-y class="log-container">
          <view v-for="(log, index) in logs" :key="index" class="log-item" :class="log.type">
            <text class="log-time">[{{ log.time }}]</text>
            <text class="log-message">{{ log.message }}</text>
          </view>
        </scroll-view>
      </view>
    </view>
  </view>
</template>

<script>
import { getWsSecureUrl } from '@/config/server.js'
export default {
  name: 'NativeWsTest',
  data() {
    return {
      // 服务器地址配置
      serverConfig: {
        host: '192.168.1.10', // 可以改为 127.0.0.1 或 192.168.1.10
        port: 5001
      },
      serverUrl: getWsSecureUrl() || 'ws://192.168.1.10:5001',
      
      // 登录相关
      email: '306859079@qq.com',
      password: '123456',
      token: null,
      userId: null,
      
      // WebSocket相关
      socket: null,
      socketConnected: false,
      authenticated: false,
      
      // 设备相关
      deviceSN: 'ESP8266_ECFABCD4FBB2',
      
      // 测试相关
      testing: false,
      testProgress: '',
      
      // 日志
      logs: []
    }
  },
  onLoad() {
    this.addLog('原生WebSocket测试页面已加载');
    // 恢复本地存储的token
    const savedToken = uni.getStorageSync('token');
    if (savedToken) {
      this.token = savedToken;
      this.addLog('已恢复本地存储的token');
    }
  },
  methods: {
    // 设置本地服务器
    // 设置本地服务器
    setLocalServer() {
      this.serverConfig.host = 'localhost';
      this.serverConfig.port = 5001;
      this.serverUrl = getWsSecureUrl() || 'ws://localhost:5001';
      this.addLog(`已切换至本地服务器: ${this.serverUrl}`, 'info');
    },
    
    // 设置网络服务器
    setNetworkServer() {
      this.serverConfig.host = '192.168.1.10';
      this.serverConfig.port = 5001;
      this.serverUrl = getWsSecureUrl() || 'ws://192.168.1.10:5001';
      this.addLog(`已切换至网络服务器: ${this.serverUrl}`, 'info');
    },

    // 添加日志
    addLog(message, type = 'info') {
      const time = new Date().toLocaleTimeString();
      this.logs.unshift({ time, message, type });
      // 限制日志数量
      if (this.logs.length > 50) {
        this.logs = this.logs.slice(0, 50);
      }
    },
    
    // 清空日志
    clearLog() {
      this.logs = [];
      this.addLog('日志已清空');
    },
    
    // 用户登录
    async login() {
      if (!this.email || !this.password) {
        this.addLog('请输入邮箱和密码', 'error');
        return;
      }
      
      this.addLog(`正在登录: ${this.email}`);
      
      try {
        const response = await uni.request({
          url: `http://${this.serverConfig.host}:${this.serverConfig.port}/api/auth/login`,
          method: 'POST',
          data: {
            email: this.email,
            password: this.password
          }
        });
        
        const result = response.data;
        this.addLog(`登录响应: ${JSON.stringify(result)}`);
        
        if (result.code === 200) {
          this.token = result.data.token;
          this.userId = result.data.user_id;
          uni.setStorageSync('token', this.token);
          
          this.addLog(`登录成功 - 用户ID: ${this.userId}`, 'success');
          this.addLog(`Token已获取，长度: ${this.token.length}`);
        } else {
          this.addLog(`登录失败: ${result.message}`, 'error');
        }
      } catch (error) {
        this.addLog(`登录错误: ${error.errMsg || error.message}`, 'error');
      }
    },
    
    // 连接原生WebSocket
    connectWebSocket() {
      if (!this.token) {
        this.addLog('请先登录获取Token', 'error');
        return;
      }
      
      try {
        this.addLog(`正在连接原生WebSocket: ${this.serverUrl}`);
        
        this.socket = uni.connectSocket({
          url: this.serverUrl,
          header: {
            'Authorization': `Bearer ${this.token}`
          }
        });
        
        this.socket.onOpen(() => {
          this.socketConnected = true;
          this.addLog('原生WebSocket连接成功', 'success');
        });
        
        this.socket.onMessage((res) => {
          this.handleWebSocketMessage(res.data);
        });
        
        this.socket.onClose(() => {
          this.socketConnected = false;
          this.authenticated = false;
          this.addLog('原生WebSocket连接关闭', 'warning');
        });
        
        this.socket.onError((error) => {
          this.addLog(`WebSocket错误: ${JSON.stringify(error)}`, 'error');
        });
        
      } catch (error) {
        this.addLog(`WebSocket连接错误: ${error.message}`, 'error');
      }
    },
    
    // 断开连接
    disconnectWebSocket() {
      if (this.socket) {
        uni.closeSocket();
        this.socket = null;
        this.socketConnected = false;
        this.authenticated = false;
        this.addLog('原生WebSocket已断开');
      }
    },
    
    // 处理WebSocket消息
    handleWebSocketMessage(data) {
      this.addLog(`收到消息: ${data}`);
      
      try {
        // 处理回显模式
        if (typeof data === 'string' && data.startsWith('Echo:')) {
          this.addLog('检测到回显模式', 'info');
          if (!this.authenticated) {
            this.authenticated = true;
            this.addLog('认证成功（回显模式）', 'success');
          }
          return;
        }
        
        const message = JSON.parse(data);
        
        if (message.type === 'auth' || message.type === 'authenticated') {
          if (message.success !== false) {
            this.authenticated = true;
            this.addLog('WebSocket认证成功', 'success');
          } else {
            this.addLog('WebSocket认证失败', 'error');
          }
        } else if (message.type === 'device_data') {
          this.addLog(`收到设备数据: ${JSON.stringify(message.data)}`, 'info');
        } else if (message.type === 'user_notification') {
          this.addLog(`收到用户通知: ${JSON.stringify(message.message)}`, 'info');
        }
      } catch (error) {
        this.addLog(`消息处理错误: ${error.message}`, 'error');
      }
    },
    
    // 使用Token认证
    authenticateWithToken() {
      if (!this.socketConnected || !this.token) {
        this.addLog('请先连接WebSocket并获取token', 'error');
        return;
      }
      
      const authMessage = {
        type: 'authenticate',
        token: this.token,
        user_id: this.userId,
        timestamp: Date.now()
      };
      
      this.sendWebSocketMessage(authMessage);
      this.addLog('发送认证请求...', 'info');
    },
    
    // 订阅设备
    subscribeDevice() {
      if (!this.authenticated || !this.deviceSN) {
        this.addLog('请先认证并输入设备SN', 'error');
        return;
      }
      
      const subscribeMessage = {
        type: 'subscribe_device',
        device_sn: this.deviceSN,
        timestamp: Date.now()
      };
      
      this.sendWebSocketMessage(subscribeMessage);
      this.addLog(`订阅设备: ${this.deviceSN}`, 'info');
    },
    
    // 订阅用户设备
    subscribeUser() {
      if (!this.authenticated || !this.userId) {
        this.addLog('请先认证并获取用户ID', 'error');
        return;
      }
      
      const subscribeMessage = {
        type: 'subscribe_user',
        user_id: this.userId,
        timestamp: Date.now()
      };
      
      this.sendWebSocketMessage(subscribeMessage);
      this.addLog(`订阅用户设备: ${this.userId}`, 'info');
    },
    
    // 发送WebSocket消息
    sendWebSocketMessage(data) {
      if (!this.socket || !this.socketConnected) {
        this.addLog('WebSocket未连接', 'error');
        return;
      }
      
      const messageStr = JSON.stringify(data);
      uni.sendSocketMessage({
        data: messageStr
      });
      this.addLog(`发送消息: ${messageStr}`, 'info');
    },
    
    // 模拟设备数据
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
      };
      
      this.addLog(`📊 模拟传感器数据: ${JSON.stringify(sensorData.sensors)}`, 'success');
    },
    
    // 一键测试完整流程
    async runFullTest() {
      if (this.testing) return;
      
      this.testing = true;
      this.testProgress = '开始一键测试...';
      
      try {
        // 1. 登录
        this.testProgress = '1. 正在登录...';
        await this.login();
        if (!this.token) throw new Error('登录失败');
        
        // 2. 连接WebSocket
        this.testProgress = '2. 连接WebSocket...';
        this.connectWebSocket();
        
        // 等待连接
        await new Promise((resolve, reject) => {
          const timeout = setTimeout(() => reject(new Error('连接超时')), 5000);
          const checkConnection = () => {
            if (this.socketConnected) {
              clearTimeout(timeout);
              resolve();
            } else {
              setTimeout(checkConnection, 500);
            }
          };
          checkConnection();
        });
        
        // 3. 认证
        this.testProgress = '3. WebSocket认证...';
        this.authenticateWithToken();
        
        // 等待认证
        await new Promise((resolve, reject) => {
          const timeout = setTimeout(() => reject(new Error('认证超时')), 3000);
          const checkAuth = () => {
            if (this.authenticated) {
              clearTimeout(timeout);
              resolve();
            } else {
              setTimeout(checkAuth, 500);
            }
          };
          checkAuth();
        });
        
        // 4. 订阅设备
        this.testProgress = '4. 订阅设备...';
        this.subscribeDevice();
        this.subscribeUser();
        
        this.testProgress = '✅ 测试完成！';
        this.addLog('一键测试完成！', 'success');
        
      } catch (error) {
        this.testProgress = `❌ 测试失败: ${error.message}`;
        this.addLog(`测试失败: ${error.message}`, 'error');
      } finally {
        this.testing = false;
      }
    }
  }
}
</script>

<style lang="scss" scoped>
.native-ws-test {
  min-height: 100vh;
  background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
  padding: 20rpx;
  
  .container {
    max-width: 800rpx;
    margin: 0 auto;
  }
  
  .header {
    text-align: center;
    margin-bottom: 40rpx;
    color: white;
    
    .title {
      display: block;
      font-size: 48rpx;
      font-weight: bold;
      margin-bottom: 20rpx;
    }
    
    .subtitle {
      display: block;
      font-size: 32rpx;
      opacity: 0.9;
    }
  }
  
  .section {
    background: white;
    border-radius: 15rpx;
    padding: 30rpx;
    margin-bottom: 25rpx;
    box-shadow: 0 10rpx 30rpx rgba(0, 0, 0, 0.1);
    
    .section-title {
      color: #333;
      margin-bottom: 20rpx;
      font-size: 36rpx;
      font-weight: 600;
    }
    
    .form-group {
      margin-bottom: 20rpx;
      
      .label {
        display: block;
        margin-bottom: 10rpx;
        font-weight: 600;
        color: #555;
        font-size: 28rpx;
      }
      
      .input {
        width: 100%;
        padding: 20rpx;
        border: 2rpx solid #ddd;
        border-radius: 8rpx;
        font-size: 28rpx;
      }
    }
    
    .button-group {
      display: flex;
      flex-wrap: wrap;
      gap: 15rpx;
      margin-bottom: 20rpx;
    }
    
    .btn {
      padding: 20rpx 30rpx;
      border: none;
      border-radius: 8rpx;
      font-size: 28rpx;
      cursor: pointer;
      transition: all 0.3s;
      
      &.btn-primary {
        background: #667eea;
        color: white;
      }
      
      &.btn-success {
        background: #28a745;
        color: white;
      }
      
      &.btn-danger {
        background: #dc3545;
        color: white;
      }
      
      &.btn-warning {
        background: #ffc107;
        color: black;
      }
      
      &.btn-info {
        background: #17a2b8;
        color: white;
      }
      
      &.btn-secondary {
        background: #6c757d;
        color: white;
      }
      
      &:disabled {
        opacity: 0.6;
        cursor: not-allowed;
      }
    }
    
    .status {
      padding: 20rpx;
      border-radius: 8rpx;
      font-weight: 600;
      font-size: 28rpx;
      text-align: center;
      
      &.success {
        background: #d4edda;
        color: #155724;
        border: 1rpx solid #c3e6cb;
      }
      
      &.error {
        background: #f8d7da;
        color: #721c24;
        border: 1rpx solid #f5c6cb;
      }
      
      &.warning {
        background: #fff3cd;
        color: #856404;
        border: 1rpx solid #ffeaa7;
      }
    }
    
    .token-display {
      background: #f8f9fa;
      padding: 20rpx;
      border-radius: 8rpx;
      margin-top: 20rpx;
      
      .token-label {
        font-weight: bold;
        margin-right: 10rpx;
      }
      
      .token-text {
        font-family: monospace;
        font-size: 24rpx;
        word-break: break-all;
      }
    }
    
    .progress {
      background: #e9ecef;
      padding: 20rpx;
      border-radius: 8rpx;
      text-align: center;
      font-weight: 600;
      color: #495057;
      margin-top: 20rpx;
    }
    
    .log-container {
      background: #1e1e1e;
      color: #fff;
      padding: 20rpx;
      border-radius: 8rpx;
      max-height: 400rpx;
      font-family: 'Courier New', monospace;
      font-size: 24rpx;
      line-height: 1.4;
      
      .log-item {
        margin-bottom: 10rpx;
        padding: 5rpx;
        border-radius: 4rpx;
        
        &.success {
          color: #28a745;
        }
        
        &.error {
          color: #dc3545;
        }
        
        &.info {
          color: #17a2b8;
        }
        
        &.warning {
          color: #ffc107;
        }
        
        .log-time {
          color: #888;
          margin-right: 10rpx;
        }
      }
    }
  }
}
</style>