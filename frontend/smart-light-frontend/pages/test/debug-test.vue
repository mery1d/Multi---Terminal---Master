<template>
  <view class="container">
    <view class="header">
      <text class="title">WebSocket调试测试</text>
    </view>
    
    <view class="controls">
      <button @tap="startDebug" class="btn primary">开始调试</button>
      <button @tap="clearLogs" class="btn danger">清空日志</button>
    </view>
    
    <view class="status">
      <text>连接状态: {{ connected ? '已连接' : '未连接' }}</text>
      <text>认证状态: {{ authenticated ? '已认证' : '未认证' }}</text>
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
      connected: false,
      authenticated: false,
      deviceSn: 'test_device_001',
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
    
    async startDebug() {
      this.clearLogs();
      this.addLog('=== 开始WebSocket调试测试 ===', 'system');
      
      try {
        // 1. 连接
        this.addLog('1. 开始连接...');
        await websocketService.connect();
        this.connected = websocketService.isConnected();
        this.addLog(`✅ 连接成功: ${this.connected}`, 'success');
        
        // 2. 监听所有可能的事件
        this.addLog('2. 设置事件监听器...');
        
        // 连接状态
        websocketService.on('connection_status_changed', (data) => {
          this.connected = data.connected;
          this.addLog(`🔔 连接状态变更: ${data.connected}`, 'info');
        });
        
        // 认证
        websocketService.on('authenticated', (data) => {
          this.authenticated = true;
          this.addLog(`✅ 认证成功: ${JSON.stringify(data)}`, 'success');
          
          // 认证成功后订阅设备
          this.addLog(`📱 订阅设备: ${this.deviceSn}`);
          websocketService.subscribeDevice(this.deviceSn);
        });
        
        // 订阅确认
        websocketService.on('subscribed', (data) => {
          this.addLog(`✅ 订阅成功: ${JSON.stringify(data)}`, 'success');
        });
        
        // 设备更新事件
        websocketService.on('device_update', (data) => {
          this.addLog(`📱 收到device_update: ${data.device_sn} - ${data.update_type}`, 'data');
          this.addLog(`数据: ${JSON.stringify(data.data)}`, 'data');
        });
        
        // 用户设备更新（关键！）
        websocketService.on('user_device_update', (data) => {
          this.addLog(`🔥 收到user_device_update: ${data.device_sn} - ${data.update_type}`, 'data');
          this.addLog(`设备名称: ${data.device_name}`, 'data');
          this.addLog(`数据: ${JSON.stringify(data.data)}`, 'data');
        });
        
        // 特定设备事件
        websocketService.on(`device_update_${this.deviceSn}`, (data) => {
          this.addLog(`🎯 收到特定设备事件: ${JSON.stringify(data)}`, 'data');
        });
        
        // 传感器数据
        websocketService.on('sensor_data', (data) => {
          this.addLog(`📊 传感器数据: ${JSON.stringify(data)}`, 'data');
        });
        
        // 设备在线/离线
        websocketService.on('device_online', (data) => {
          this.addLog(`🟢 设备上线: ${data.device_sn}`, 'success');
        });
        
        websocketService.on('device_offline', (data) => {
          this.addLog(`🔴 设备下线: ${data.device_sn}`, 'warning');
        });
        
        // 错误事件
        websocketService.on('connection_error', (error) => {
          this.addLog(`❌ 连接错误: ${error}`, 'error');
        });
        
        websocketService.on('error', (error) => {
          this.addLog(`❌ 错误: ${error}`, 'error');
        });
        
        this.addLog('3. 所有事件监听器已设置完成', 'info');
        
      } catch (error) {
        this.addLog(`❌ 调试失败: ${error.message}`, 'error');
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
    websocketService.disconnect();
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

.danger {
  background: #FF3B30;
  color: white;
}

.status {
  margin-bottom: 20px;
  padding: 10px;
  background: #f0f0f0;
  border-radius: 6px;
}

.status text {
  display: block;
  margin: 5px 0;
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
  font-size: 12px;
}

.log-system { color: #8e8e93; }
.log-info { color: #007AFF; }
.log-success { color: #34c759; }
.log-error { color: #ff3b30; }
.log-data { color: #af52de; }
</style>