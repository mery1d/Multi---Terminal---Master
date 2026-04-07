# 设备控制响应监听指南

## 概述

本指南描述了如何在发送设备控制命令后监听设备状态更新，实现前端与后端的实时状态同步。

## 实现方案

### 1. 轮询机制（推荐）

由于MQTT消息是异步的，我们采用轮询机制来检查设备状态更新。

#### 前端实现示例

```javascript
class DeviceControlManager {
    constructor() {
        this.baseURL = 'http://localhost:5000';
        this.token = localStorage.getItem('token');
        this.pollInterval = null;
    }

    /**
     * 发送控制命令并监听响应
     */
    async controlAndWaitResponse(deviceSN, controlData) {
        try {
            // 1. 发送控制命令
            const controlResponse = await this.sendControlCommand(controlData);
            
            if (!controlResponse.success) {
                throw new Error('控制命令发送失败');
            }

            // 2. 立即请求状态更新
            await this.requestStatusUpdate(deviceSN, controlData.type);
            
            // 3. 轮询获取最新状态
            return await this.pollForStatusChange(deviceSN, controlData);
            
        } catch (error) {
            console.error('控制失败:', error);
            throw error;
        }
    }

    /**
     * 发送控制命令
     */
    async sendControlCommand(controlData) {
        const endpoint = this.getControlEndpoint(controlData.type);
        
        const response = await fetch(`${this.baseURL}${endpoint}`, {
            method: 'POST',
            headers: {
                'Content-Type': 'application/json',
                'Authorization': `Bearer ${this.token}`
            },
            body: JSON.stringify(controlData)
        });
        
        return await response.json();
    }

    /**
     * 获取对应的控制端点
     */
    getControlEndpoint(type) {
        const endpoints = {
            'light': '/api/device/light/control',
            'screen': '/api/device/screen/control',
            'batch': '/api/control/batch'
        };
        return endpoints[type] || '/api/device/control';
    }

    /**
     * 请求状态更新
     */
    async requestStatusUpdate(deviceSN, type) {
        await fetch(`${this.baseURL}/api/device/status`, {
            method: 'POST',
            headers: {
                'Content-Type': 'application/json',
                'Authorization': `Bearer ${this.token}`
            },
            body: JSON.stringify({
                type: type
            })
        });
    }

    /**
     * 轮询状态变化
     */
    async pollForStatusChange(deviceSN, originalData, maxRetries = 10, interval = 500) {
        let retries = 0;
        
        return new Promise((resolve, reject) => {
            this.pollInterval = setInterval(async () => {
                try {
                    const status = await this.getDeviceStatus(deviceSN);
                    
                    if (this.isStatusChanged(status, originalData)) {
                        clearInterval(this.pollInterval);
                        resolve({
                            success: true,
                            status: status,
                            message: '状态更新成功'
                        });
                    }
                    
                    retries++;
                    if (retries >= maxRetries) {
                        clearInterval(this.pollInterval);
                        reject(new Error('状态更新超时'));
                    }
                    
                } catch (error) {
                    clearInterval(this.pollInterval);
                    reject(error);
                }
            }, interval);
        });
    }

    /**
     * 获取设备状态
     */
    async getDeviceStatus(deviceSN) {
        const response = await fetch(`${this.baseURL}/api/device/status`, {
            method: 'GET',
            headers: {
                'Authorization': `Bearer ${this.token}`
            }
        });
        
        const result = await response.json();
        return result.data;
    }

    /**
     * 检查状态是否已更新
     */
    isStatusChanged(currentStatus, originalData) {
        if (originalData.type === 'light') {
            return currentStatus.light.switch === originalData.power &&
                   currentStatus.light.brightness === originalData.brightness;
        }
        
        if (originalData.type === 'screen') {
            return currentStatus.screen.brightness === originalData.brightness;
        }
        
        return true; // 默认认为已更新
    }

    /**
     * 停止轮询
     */
    stopPolling() {
        if (this.pollInterval) {
            clearInterval(this.pollInterval);
            this.pollInterval = null;
        }
    }
}

// 使用示例
const controller = new DeviceControlManager();

// 控制灯光
async function controlLightExample() {
    try {
        const result = await controller.controlAndWaitResponse('ESP8266_ABC123', {
            type: 'light',
            power: true,
            brightness: 80,
            mode: 2
        });
        
        console.log('控制成功:', result);
    } catch (error) {
        console.error('控制失败:', error);
    }
}
```

### 2. 后端状态查询API

#### 获取设备状态
```
GET /api/device/status
Authorization: Bearer <token>
```

响应示例：
```json
{
  "code": 200,
  "message": "设备状态获取成功",
  "data": {
    "device_info": {
      "device_sn": "ESP8266_ECFABCD4FBB2",
      "device_name": "智能台灯",
      "online_status": 1,
      "last_online": "2025-09-03T21:00:00",
      "bound_time": "2025-09-03T20:00:00"
    },
    "light": {
      "switch": 1,
      "brightness": 75,
      "mode": "1"
    },
    "screen": {
      "brightness": 80,
      "active": 1,
      "dim_time": 60,
      "off_time": 120
    },
    "sensor": {
      "temperature": 22.5,
      "humidity": 60.0,
      "last_update": "2025-09-03T21:00:00"
    }
  }
}
```

#### 请求状态更新
```
POST /api/device/status
Authorization: Bearer <token>
Content-Type: application/json

{
  "type": "light"  // 可选值: light, screen, sensor, all
}
```

## 使用流程

1. **发送控制命令** → 返回成功状态
2. **立即请求状态更新** → 触发设备上报最新状态
3. **轮询检查状态** → 验证设备是否响应
4. **获取最终状态** → 确认控制结果

## 错误处理

### 超时处理
```javascript
const MAX_RETRIES = 10;
const POLL_INTERVAL = 500; // 毫秒

// 在轮询中加入超时检测
setTimeout(() => {
    controller.stopPolling();
    console.error('状态更新超时');
}, MAX_RETRIES * POLL_INTERVAL);
```

### 网络错误重试
```javascript
async function retryOnError(operation, maxRetries = 3) {
    for (let i = 0; i < maxRetries; i++) {
        try {
            return await operation();
        } catch (error) {
            if (i === maxRetries - 1) throw error;
            await new Promise(resolve => setTimeout(resolve, 1000 * (i + 1)));
        }
    }
}
```

## 最佳实践

1. **合理设置轮询间隔**：建议500ms-1000ms
2. **设置最大重试次数**：防止无限轮询
3. **及时清理轮询**：组件卸载时停止轮询
4. **用户反馈**：显示"正在更新"状态提示
5. **错误提示**：提供友好的错误信息

## 测试用例

```javascript
// 测试控制流程
async function testControlFlow() {
    const controller = new DeviceControlManager();
    
    // 测试1：正常控制
    await controller.controlAndWaitResponse('test_device', {
        type: 'light',
        power: true,
        brightness: 50
    });
    
    // 测试2：超时处理
    try {
        await controller.controlAndWaitResponse('offline_device', {
            type: 'screen',
            brightness: 100
        }, 5, 200); // 更短的超时
    } catch (error) {
        console.assert(error.message === '状态更新超时');
    }
}
```