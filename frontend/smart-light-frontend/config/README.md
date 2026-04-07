# 全局服务器配置说明

## 概述

本项目使用 `config/server.js` 作为全局服务器配置文件，统一管理所有IP地址和端口配置。这样可以避免在多个文件中重复修改IP地址。

## 配置结构

### 开发环境配置 (DEV_CONFIG)
```javascript
{
  API_BASE_URL: 'http://192.168.1.8:5000',      // API接口地址
  WS_BASE_URL: 'http://192.168.1.8:5000',      // WebSocket连接地址
  WS_SECURE_URL: 'ws://192.168.1.8:5000',      // 安全WebSocket地址
  DEVICE_DEFAULT_IP: '192.168.1.8'            // 设备默认IP
}
```

### 生产环境配置 (PROD_CONFIG)
```javascript
{
  API_BASE_URL: 'http://192.168.1.8:5000',
  WS_BASE_URL: 'http://192.168.1.8:5000',
  WS_SECURE_URL: 'ws://192.168.1.8:5000',
  DEVICE_DEFAULT_IP: '192.168.1.8'
}
```

## 使用方法

### 1. 修改IP地址

编辑 `config/server.js` 文件，修改 `DEV_CONFIG` 和 `PROD_CONFIG` 中的IP地址：

```javascript
const DEV_CONFIG = {
  API_BASE_URL: 'http://你的新IP:5000',
  WS_BASE_URL: 'http://你的新IP:5000',
  WS_SECURE_URL: 'ws://你的新IP:5000',
  DEVICE_DEFAULT_IP: '你的新IP'
};
```

### 2. 在代码中使用

#### API请求
```javascript
import { getApiBaseUrl } from '@/config/server.js';

const BASE_URL = getApiBaseUrl();
// 使用: `${BASE_URL}/api/endpoint`
```

#### WebSocket连接
```javascript
import { getWsBaseUrl, getWsSecureUrl } from '@/config/server.js';

// Socket.IO
const socket = io(getWsBaseUrl(), { ... });

// 原生WebSocket
const ws = new WebSocket(getWsSecureUrl() + '/socket.io/?token=xxx');
```

#### 设备管理
```javascript
import { getDeviceDefaultIp } from '@/config/server.js';

export default {
  data() {
    return {
      ipAddress: getDeviceDefaultIp()
    };
  }
};
```

### 3. 动态设置IP（可选）

如果需要运行时动态设置IP，可以使用：

```javascript
import { updateServerIp } from '@/config/server.js';

// 更新所有配置中的IP地址
updateServerIp('192.168.1.100');
```

## 已更新的文件

以下文件已更新为使用全局配置：

1. `utils/request.js` - API基础URL
2. `utils/websocket.js` - WebSocket连接地址
3. `services/websocket-service.js` - WebSocket服务
4. `pages/device/manage.vue` - 设备IP配置
5. `pages/websocket-test/websocket-test.vue` - 测试页面
6. `pages/test/service-test.vue` - 测试页面
7. `pages/test/direct-test.vue` - 测试页面
8. `static/websocket-test.html` - 静态测试页面
9. `pages/test/minimal-test.html` - 最小化测试页面

## 注意事项

1. **测试文件**：测试目录中的文件已直接替换为新的IP地址（192.168.1.8），如果需要使用全局配置，请手动更新。

2. **打包文件**：`dist/` 目录下的打包文件包含旧的IP地址，需要重新打包项目：
   ```bash
   npm run build
   ```

3. **环境变量**：可以通过设置环境变量来覆盖默认配置：
   ```bash
   VUE_APP_API_URL=http://your-ip:5000 npm run serve
   ```