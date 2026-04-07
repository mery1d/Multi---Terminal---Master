# WebSocket服务使用指南

## 概述

项目已整合websocket-test.vue的完整WebSocket功能，提供了统一的WebSocket服务`websocket-service.js`，支持Socket.IO协议，兼容uni-app和H5环境。

## 快速开始

### 1. 引入WebSocket服务

```javascript
import websocketService from '@/services/websocket-service.js';
```

### 2. 建立连接

```javascript
// 异步连接
async function connectWebSocket() {
  try {
    await websocketService.connect();
    console.log('WebSocket连接成功');
  } catch (error) {
    console.error('连接失败:', error);
  }
}
```

### 3. 订阅设备更新

```javascript
// 订阅特定设备
websocketService.subscribeDevice('ESP8266_ECFABCD4FBB2');

// 订阅用户所有设备
websocketService.subscribeUserDevices();
```

### 4. 监听设备更新

```javascript
// 监听特定设备更新
websocketService.on('device_update_ESP8266_ECFABCD4FBB2', (data) => {
  console.log('收到设备更新:', data);
  // 更新UI状态
});

// 监听所有设备更新
websocketService.on('device_update', (data) => {
  console.log('收到用户设备更新:', data);
  if (data.device_sn === currentDeviceSN) {
    updateDeviceUI(data.data);
  }
});
```

### 5. 断开连接

```javascript
websocketService.disconnect();
```

## 完整示例

```vue
<template>
  <view>
    <text>设备状态: {{ deviceStatus.online ? '在线' : '离线' }}</text>
    <text>温度: {{ deviceData.temperature }}°C</text>
    <text>湿度: {{ deviceData.humidity }}%</text>
  </view>
</template>

<script setup>
import { ref, onMounted, onUnmounted } from 'vue';
import websocketService from '@/services/websocket-service.js';

const deviceData = ref({
  temperature: 25,
  humidity: 50,
  online: false
});

const deviceSN = 'ESP8266_ECFABCD4FBB2';

onMounted(async () => {
  try {
    // 建立WebSocket连接
    await websocketService.connect();
    
    // 订阅特定设备
    websocketService.subscribeDevice(deviceSN);
    
    // 监听设备更新
    websocketService.on('device_update', (data) => {
      if (data.device_sn === deviceSN) {
        deviceData.value = {
          temperature: data.data.sensor?.temperature || 25,
          humidity: data.data.sensor?.humidity || 50,
          online: data.data.status?.online || false
        };
      }
    });
    
  } catch (error) {
    console.error('WebSocket初始化失败:', error);
  }
});

onUnmounted(() => {
  websocketService.disconnect();
});
</script>
```

## API参考

### WebSocketService方法

| 方法 | 描述 | 参数 |
|------|------|------|
| `connect()` | 建立WebSocket连接 | 无 |
| `disconnect()` | 断开WebSocket连接 | 无 |
| `subscribeDevice(deviceSN)` | 订阅特定设备 | `deviceSN: string` |
| `subscribeUserDevices()` | 订阅用户所有设备 | 无 |
| `on(event, callback)` | 监听事件 | `event: string, callback: function` |
| `off(event, callback)` | 移除事件监听 | `event: string, callback: function` |
| `isConnected()` | 检查是否已连接 | 无 |
| `getConnectionState()` | 获取连接状态详情 | 无 |

### 事件类型

| 事件名 | 描述 | 数据格式 |
|--------|------|----------|
| `device_update` | 设备状态更新 | `{ device_sn: string, data: object }` |
| `connection_status_changed` | 连接状态变化 | `{ connected: boolean, reason?: string }` |
| `authenticated` | 认证成功 | 认证信息 |
| `error` | 错误事件 | 错误信息 |

### 数据格式

设备更新数据格式：
```javascript
{
  device_sn: "ESP8266_ECFABCD4FBB2",
  data: {
    device_name: "智能台灯",
    status: {
      online: true,
      last_seen: "2024-01-01T12:00:00Z"
    },
    light: {
      switch: true,
      brightness: 75,
      mode: 0
    },
    screen: {
      brightness: 80
    },
    sensor: {
      temperature: 23.5,
      humidity: 45.2
    }
  }
}
```

## 最佳实践

### 1. 错误处理
```javascript
try {
  await websocketService.connect();
} catch (error) {
  if (error.message.includes('Token')) {
    // 跳转到登录页
    uni.redirectTo({ url: '/pages/login/login' });
  } else {
    // 显示网络错误提示
    uni.showToast({ title: '网络连接失败', icon: 'none' });
  }
}
```

### 2. 页面生命周期管理
```javascript
// 在onShow中建立连接
onShow(() => {
  setupWebSocket();
});

// 在onHide中断开连接
onHide(() => {
  websocketService.disconnect();
});
```

### 3. 内存管理
```javascript
// 在页面卸载时清理所有监听器
onUnmounted(() => {
  websocketService.disconnect();
});
```

### 4. 状态同步
```javascript
// 获取初始状态后建立WebSocket
const loadInitialData = async () => {
  const deviceData = await getDeviceDetail(deviceSN);
  updateDeviceUI(deviceData.data);
  
  // 然后建立WebSocket实时同步
  await websocketService.connect();
  websocketService.subscribeDevice(deviceSN);
};
```

## 兼容性说明

- **uni-app**: 使用`@/utils/socket.io.js`兼容版本
- **H5**: 自动加载CDN或本地Socket.IO库
- **微信小程序**: 使用WebSocket API兼容模式
- **APP**: 原生Socket.IO支持

## 调试技巧

1. **查看连接状态**
```javascript
console.log('连接状态:', websocketService.getConnectionState());
```

2. **监听所有事件**
```javascript
websocketService.on('*', (event, data) => {
  console.log(`收到事件 ${event}:`, data);
});
```

3. **测试连接**
```javascript
// 在控制台测试
await websocketService.connect();
websocketService.subscribeDevice('ESP8266_ECFABCD4FBB2');
```