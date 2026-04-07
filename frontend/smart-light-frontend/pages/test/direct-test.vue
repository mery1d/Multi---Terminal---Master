<template>
  <view class="container">
    <view class="header">
      <text class="title">直接Socket.IO测试（仿照websocket-test.vue）</text>
    </view>
    
    <view class="controls">
      <button @tap="testDirectConnection" class="btn primary">测试直接连接</button>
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
export default {
  data() {
    return {
      logs: [],
      socket: null,
      token: 'eyJ0eXAiOiJKV1QiLCJhbGciOiJIUzI1NiJ9.eyJmcmVzaCI6ZmFsc2UsImlhdCI6MTczNTY4NjY1NSwianRpIjoiZDE2NTI4ZGQtZDMwYi00M2Q2LTg4MDAtZjc1NTg2ZGVkZGI1IiwidHlwZSI6ImFjY2VzcyIsInN1YiI6IjE4Ni4xNjcuMTI0LjE5IiwibmJmIjoxNzM1Njg2NjU1LCJjc3JmIjoiM2YyYzI0NTktODQzMi00ZjVlLTk1ZGQtZTRjNWM5ZWIzMTQ2IiwiZXhwIjoxNzM1NzczMDU1fQ.0VZVvI8K8qI0wXkXkXkXkXkXkXkXkXkXk',
      deviceSn: 'test_device_001'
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
    
    async testDirectConnection() {
      this.addLog('=== 开始直接Socket.IO连接测试 ===', 'system');
      
      try {
        // 1. 检查Socket.IO库
        this.addLog('检查Socket.IO库...');
        if (typeof io === 'undefined') {
          this.addLog('Socket.IO未定义，尝试加载...', 'error');
          
          // 尝试加载CDN
          const script = document.createElement('script');
          script.src = 'https://cdnjs.cloudflare.com/ajax/libs/socket.io/4.7.5/socket.io.js';
          document.head.appendChild(script);
          
          await new Promise((resolve) => {
            script.onload = () => {
              this.addLog('Socket.IO CDN加载成功', 'success');
              resolve();
            };
            script.onerror = () => {
              this.addLog('CDN加载失败，尝试本地库...', 'warning');
              const localScript = document.createElement('script');
              localScript.src = '/static/socket.io.min.js';
              document.head.appendChild(localScript);
              
              localScript.onload = () => {
                this.addLog('本地Socket.IO加载成功', 'success');
                resolve();
              };
              localScript.onerror = () => {
                this.addLog('Socket.IO库加载失败', 'error');
                resolve();
              };
            };
          });
        }
        
        if (typeof io === 'undefined') {
          this.addLog('Socket.IO库仍然不可用', 'error');
          return;
        }
        
        // 2. 创建连接（完全仿照websocket-test.vue）
        this.addLog('创建Socket.IO连接...');
        this.socket = io('http://localhost:5000', {
          transports: ['websocket', 'polling'],
          timeout: 10000,
          forceNew: true,
          reconnection: true,
          reconnectionAttempts: 5,
          reconnectionDelay: 1000,
          query: {
            token: this.token
          }
        });
        
        // 3. 设置事件监听器（完全仿照）
        this.socket.on('connect', () => {
          this.addLog('✅ Socket.IO连接成功', 'success');
          this.socket.emit('authenticate', { token: this.token });
        });
        
        this.socket.on('authenticated', (data) => {
          this.addLog('✅ 认证成功', 'success');
          this.socket.emit('subscribe_device', this.deviceSn);
        });
        
        // 🔥 关键：监听user_device_update事件
        this.socket.on('user_device_update', (data) => {
          this.addLog('🔥 收到user_device_update事件！', 'data');
          this.addLog(`设备SN: ${data.device_sn}`, 'data');
          this.addLog(`设备名称: ${data.device_name}`, 'data');
          this.addLog(`更新类型: ${data.update_type}`, 'data');
          this.addLog(`完整数据: ${JSON.stringify(data, null, 2)}`, 'data');
        });
        
        this.socket.on('subscribed', (data) => {
          this.addLog(`✅ 订阅成功: ${JSON.stringify(data)}`, 'success');
        });
        
        this.socket.on('connect_error', (error) => {
          this.addLog(`❌ 连接错误: ${error.message}`, 'error');
        });
        
        this.socket.on('disconnect', (reason) => {
          this.addLog(`🔗 断开连接: ${reason}`, 'warning');
        });
        
        this.socket.on('error', (data) => {
          this.addLog(`❌ 错误: ${JSON.stringify(data)}`, 'error');
        });
        
        this.addLog('事件监听器设置完成，等待数据...', 'info');
        
      } catch (error) {
        this.addLog(`测试失败: ${error.message}`, 'error');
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
    if (this.socket) {
      this.socket.disconnect();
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