<template>
  <view class="container">
    <view class="header">
      <text class="title">WebSocket服务测试</text>
    </view>
    
    <view class="controls">
      <button @tap="testService" class="btn primary">测试封装服务</button>
      <button @tap="testDirect" class="btn secondary">测试直接连接</button>
      <button @tap="clearLogs" class="btn danger">清空日志</button>
    </view>
    
    <view class="logs">
      <view v-for="(log, index) in logs" :key="index" class="log-item">
        <text :class="getLogClass(log.type)">{{ log.message }}</text>
      </view>
    </view>
  </view>
</template>

<script>
import websocketService from '@/services/websocket-service.js';

export default {
  data() {
    return {
      logs: [],
      serviceSocket: null,
      directSocket: null,
      token: 'eyJ0eXAiOiJKV1QiLCJhbGciOiJIUzI1NiJ9.eyJmcmVzaCI6ZmFsc2UsImlhdCI6MTczNTY4NjY1NSwianRpIjoiZDE2NTI4ZGQtZDMwYi00M2Q2LTg4MDAtZjc1NTg2ZGVkZGI1IiwidHlwZSI6ImFjY2VzcyIsInN1YiI6IjE4Ni4xNjcuMTI0LjE5IiwibmJmIjoxNzM1Njg2NjU1LCJjc3JmIjoiM2YyYzI0NTktODQzMi00ZjVlLTk1ZGQtZTRjNWM5ZWIzMTQ2IiwiZXhwIjoxNzM1NzczMDU1fQ.0VZVvI8K8qI0wXkXkXkXkXkXkXkXkXkXk'
    };
  },
  
  methods: {
    addLog(message, type = 'info') {
      const timestamp = new Date().toLocaleTimeString();
      this.logs.unshift({
        message: `[${timestamp}] ${message}`,
        type: type
      });
    },
    
    async testService() {
      this.addLog('=== 开始测试封装服务 ===', 'system');
      
      try {
        // 使用封装服务连接
        this.addLog('使用websocketService.connect()...', 'info');
        await websocketService.connect();
        
        // 监听事件
        websocketService.on('connection_status_changed', (data) => {
          this.addLog(`服务状态变更: ${JSON.stringify(data)}`, 'success');
        });
        
        websocketService.on('authenticated', (data) => {
          this.addLog(`服务认证成功: ${JSON.stringify(data)}`, 'success');
        });
        
        websocketService.on('device_update', (data) => {
          this.addLog(`服务收到设备更新: ${data.device_sn}`, 'data');
          this.addLog(`完整数据: ${JSON.stringify(data)}`, 'data');
        });
        
        websocketService.on('subscribed', (data) => {
          this.addLog(`服务订阅成功: ${JSON.stringify(data)}`, 'success');
        });
        
        // 订阅设备
        this.addLog('订阅设备: test_device_001', 'info');
        websocketService.subscribeDevice('test_device_001');
        
        this.serviceSocket = websocketService;
        
      } catch (error) {
        this.addLog(`服务测试失败: ${error.message}`, 'error');
      }
    },
    
    async testDirect() {
      this.addLog('=== 开始测试直接连接 ===', 'system');
      
      try {
        // 直接Socket.IO连接
        this.addLog('创建直接Socket.IO连接...', 'info');
        
        if (typeof io === 'undefined') {
          this.addLog('Socket.IO未定义，尝试加载...', 'error');
          return;
        }
        
        const socket = io('http://localhost:5000', {
          transports: ['websocket', 'polling'],
          timeout: 10000,
          forceNew: true,
          reconnection: true,
          reconnectionAttempts: 5,
          reconnectionDelay: 1000,
          query: { token: this.token }
        });
        
        this.directSocket = socket;
        
        socket.on('connect', () => {
          this.addLog('直接连接成功', 'success');
          socket.emit('authenticate', { token: this.token });
        });
        
        socket.on('authenticated', (data) => {
          this.addLog(`直接认证成功: ${JSON.stringify(data)}`, 'success');
          socket.emit('subscribe_device', 'test_device_001');
        });
        
        socket.on('user_device_update', (data) => {
          this.addLog(`直接收到user_device_update: ${data.device_sn}`, 'data');
          this.addLog(`完整数据: ${JSON.stringify(data)}`, 'data');
        });
        
        socket.on('subscribed', (data) => {
          this.addLog(`直接订阅成功: ${JSON.stringify(data)}`, 'success');
        });
        
        socket.on('connect_error', (error) => {
          this.addLog(`直接连接错误: ${error.message}`, 'error');
        });
        
        socket.on('error', (error) => {
          this.addLog(`直接错误: ${JSON.stringify(error)}`, 'error');
        });
        
      } catch (error) {
        this.addLog(`直接测试失败: ${error.message}`, 'error');
      }
    },
    
    clearLogs() {
      this.logs = [];
    },
    
    getLogClass(type) {
      const classes = {
        system: 'log-system',
        info: 'log-info',
        success: 'log-success',
        error: 'log-error',
        data: 'log-data'
      };
      return classes[type] || 'log-info';
    }
  },
  
  onUnload() {
    if (this.serviceSocket) {
      this.serviceSocket.disconnect();
    }
    if (this.directSocket) {
      this.directSocket.disconnect();
    }
  }
};
</script>

<style>
.container {
  padding: 20px;
}

.header {
  text-align: center;
  margin-bottom: 20px;
}

.title {
  font-size: 24px;
  font-weight: bold;
  color: #333;
}

.controls {
  display: flex;
  gap: 10px;
  margin-bottom: 20px;
}

.btn {
  flex: 1;
  padding: 12px 20px;
  border: none;
  border-radius: 6px;
  font-size: 14px;
  cursor: pointer;
}

.primary {
  background: #007AFF;
  color: white;
}

.secondary {
  background: #5AC8FA;
  color: white;
}

.danger {
  background: #FF3B30;
  color: white;
}

.logs {
  background: #f5f5f5;
  border-radius: 8px;
  padding: 10px;
  max-height: 400px;
  overflow-y: auto;
}

.log-item {
  margin-bottom: 5px;
  padding: 5px;
  border-bottom: 1px solid #eee;
}

.log-system { color: #8e8e93; }
.log-info { color: #007AFF; }
.log-success { color: #34c759; }
.log-error { color: #ff3b30; }
.log-data { color: #af52de; }
</style>