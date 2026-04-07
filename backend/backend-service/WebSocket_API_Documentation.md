# LightLink Station WebSocket API 文档

## 概述
LightLink Station 提供 WebSocket 实时通信接口，用于设备状态实时推送、控制响应和系统通知。前端可通过 WebSocket 连接实现与设备的实时双向通信。

## 连接建立

### 连接地址
```
ws://localhost:5000/ws
```

### 连接示例
```javascript
const ws = new WebSocket('ws://localhost:5000/ws');

ws.onopen = function(event) {
    console.log('WebSocket连接已建立');
};

ws.onmessage = function(event) {
    const data = JSON.parse(event.data);
    console.log('收到消息:', data);
    handleMessage(data);
};

ws.onclose = function(event) {
    console.log('WebSocket连接已关闭');
};

ws.onerror = function(error) {
    console.error('WebSocket错误:', error);
};
```

## 消息格式

### 通用消息结构
所有消息采用 JSON 格式，包含以下字段：

```json
{
    "type": "消息类型",
    "device_sn": "设备序列号",
    "device_name": "设备名称",
    "data": {具体数据},
    "timestamp": "2024-01-01T12:00:00.123456"
}
```

## 消息类型详解

### 1. 实时数据推送 (realtime_update)
当设备状态发生变化时，服务器主动推送更新。

**消息示例：**
```json
{
    "type": "realtime_update",
    "device_sn": "ESP8266_ABC123",
    "device_name": "智能灯带",
    "update_type": "light_state",
    "data": {
        "type": "light_state",
        "light": {
            "isOn": true,
            "brightnessPercent": 75,
            "mode": 2,
            "color": "#FF0000"
        },
        "ts": 1704067200
    },
    "timestamp": "2024-01-01T12:00:00.123456"
}
```

### 2. 灯光状态更新 (light_state)
```json
{
    "type": "light_state",
    "device_sn": "ESP8266_ABC123",
    "device_name": "智能灯带",
    "update_type": "light_state",
    "data": {
        "type": "light_state",
        "light": {
            "isOn": true,
            "brightnessPercent": 75,
            "mode": 2,
            "color": "#FF0000"
        },
        "ts": 1704067200
    },
    "timestamp": "2024-01-01T12:00:00.123456"
}
```

### 3. 屏幕状态更新 (screen_state)
```json
{
    "type": "screen_state",
    "device_sn": "ESP8266_ABC123",
    "device_name": "智能显示屏",
    "update_type": "screen_state",
    "data": {
        "type": "screen_state",
        "screen": {
            "brightness": 80,
            "is_active": true,
            "dim_time_s": 60,
            "off_time_s": 120
        },
        "ts": 1704067200
    },
    "timestamp": "2024-01-01T12:00:00.123456"
}
```

### 4. 传感器数据更新 (sensor_data)
```json
{
    "type": "sensor_data",
    "device_sn": "ESP8266_ABC123",
    "device_name": "环境监测器",
    "update_type": "sensor_data",
    "data": {
        "type": "sensor_data",
        "sensors": {
            "temperature": 25.5,
            "humidity": 65.2,
            "light_level": 800.5
        },
        "ts": 1704067200
    },
    "timestamp": "2024-01-01T12:00:00.123456"
}
```

### 5. 设备上线通知 (device_online)
```json
{
    "type": "device_online",
    "device_sn": "ESP8266_ABC123",
    "device_name": "智能灯带",
    "data": {
        "online": true,
        "last_seen": "2024-01-01T12:00:00.123456"
    },
    "timestamp": "2024-01-01T12:00:00.123456"
}
```

### 6. 设备离线通知 (device_offline)
```json
{
    "type": "device_offline",
    "device_sn": "ESP8266_ABC123",
    "device_name": "智能灯带",
    "data": {
        "online": false,
        "offline_duration": 300,
        "last_seen": "2024-01-01T11:55:00.123456"
    },
    "timestamp": "2024-01-01T12:00:00.123456"
}
```

## 前端消息处理

### 完整示例代码

```javascript
class LightLinkWebSocket {
    constructor(url = 'ws://localhost:5000/ws') {
        this.url = url;
        this.ws = null;
        this.reconnectInterval = 5000; // 重连间隔5秒
        this.maxReconnectAttempts = 10;
        this.reconnectAttempts = 0;
        this.messageHandlers = new Map();
        
        this.initializeHandlers();
    }

    initializeHandlers() {
        // 注册消息处理器
        this.on('light_state', this.handleLightState.bind(this));
        this.on('screen_state', this.handleScreenState.bind(this));
        this.on('sensor_data', this.handleSensorData.bind(this));
        this.on('device_online', this.handleDeviceOnline.bind(this));
        this.on('device_offline', this.handleDeviceOffline.bind(this));
    }

    connect() {
        try {
            this.ws = new WebSocket(this.url);
            
            this.ws.onopen = (event) => {
                console.log('✅ WebSocket连接成功');
                this.reconnectAttempts = 0;
                this.onConnected && this.onConnected();
            };

            this.ws.onmessage = (event) => {
                try {
                    const data = JSON.parse(event.data);
                    console.log('📨 收到消息:', data);
                    this.handleMessage(data);
                } catch (error) {
                    console.error('❌ 消息解析失败:', error);
                }
            };

            this.ws.onclose = (event) => {
                console.log('🔌 WebSocket连接关闭:', event.code, event.reason);
                this.attemptReconnect();
            };

            this.ws.onerror = (error) => {
                console.error('❌ WebSocket错误:', error);
            };

        } catch (error) {
            console.error('❌ WebSocket连接失败:', error);
            this.attemptReconnect();
        }
    }

    handleMessage(data) {
        const handler = this.messageHandlers.get(data.update_type || data.type);
        if (handler) {
            handler(data);
        } else {
            console.warn('⚠️ 未处理的消息类型:', data.type);
        }
    }

    on(messageType, handler) {
        this.messageHandlers.set(messageType, handler);
    }

    // 消息处理器
    handleLightState(data) {
        const { device_sn, device_name, data: { light } } = data;
        console.log(`💡 设备 ${device_name}(${device_sn}) 灯光状态更新:`, light);
        
        // 更新UI
        this.updateLightUI(device_sn, light);
    }

    handleScreenState(data) {
        const { device_sn, device_name, data: { screen } } = data;
        console.log(`📺 设备 ${device_name}(${device_sn}) 屏幕状态更新:`, screen);
        
        // 更新UI
        this.updateScreenUI(device_sn, screen);
    }

    handleSensorData(data) {
        const { device_sn, device_name, data: { sensors } } = data;
        console.log(`🌡️ 设备 ${device_name}(${device_sn}) 传感器数据:`, sensors);
        
        // 更新UI
        this.updateSensorUI(device_sn, sensors);
    }

    handleDeviceOnline(data) {
        const { device_sn, device_name } = data;
        console.log(`🟢 设备 ${device_name}(${device_sn}) 已上线`);
        
        // 更新设备状态
        this.updateDeviceStatus(device_sn, true);
    }

    handleDeviceOffline(data) {
        const { device_sn, device_name, data: { offline_duration } } = data;
        console.log(`🔴 设备 ${device_name}(${device_sn}) 已离线 ${offline_duration}秒`);
        
        // 更新设备状态
        this.updateDeviceStatus(device_sn, false);
    }

    // UI更新方法（需要根据实际前端框架实现）
    updateLightUI(device_sn, lightData) {
        // 实现灯光状态UI更新
        const lightElement = document.querySelector(`[data-device="${device_sn}"] .light-status`);
        if (lightElement) {
            lightElement.classList.toggle('active', lightData.isOn);
            lightElement.querySelector('.brightness').textContent = `${lightData.brightnessPercent}%`;
        }
    }

    updateScreenUI(device_sn, screenData) {
        // 实现屏幕状态UI更新
        const screenElement = document.querySelector(`[data-device="${device_sn}"] .screen-status`);
        if (screenElement) {
            screenElement.classList.toggle('active', screenData.is_active);
            screenElement.querySelector('.brightness').textContent = `${screenData.brightness}%`;
        }
    }

    updateSensorUI(device_sn, sensorData) {
        // 实现传感器数据UI更新
        const sensorElement = document.querySelector(`[data-device="${device_sn}"] .sensor-data`);
        if (sensorElement) {
            sensorElement.querySelector('.temperature').textContent = `${sensorData.temperature}°C`;
            sensorElement.querySelector('.humidity').textContent = `${sensorData.humidity}%`;
            sensorElement.querySelector('.light-level').textContent = `${sensorData.light_level} lux`;
        }
    }

    updateDeviceStatus(device_sn, isOnline) {
        // 实现设备在线状态UI更新
        const deviceElement = document.querySelector(`[data-device="${device_sn}"]`);
        if (deviceElement) {
            deviceElement.classList.toggle('online', isOnline);
            deviceElement.classList.toggle('offline', !isOnline);
        }
    }

    attemptReconnect() {
        if (this.reconnectAttempts < this.maxReconnectAttempts) {
            this.reconnectAttempts++;
            console.log(`🔄 尝试重连 ${this.reconnectAttempts}/${this.maxReconnectAttempts}`);
            
            setTimeout(() => {
                this.connect();
            }, this.reconnectInterval);
        } else {
            console.error('❌ 达到最大重连次数，停止重连');
        }
    }

    disconnect() {
        if (this.ws) {
            this.ws.close();
        }
    }

    send(message) {
        if (this.ws && this.ws.readyState === WebSocket.OPEN) {
            this.ws.send(JSON.stringify(message));
        } else {
            console.error('❌ WebSocket未连接');
        }
    }
}

// 使用示例
const wsClient = new LightLinkWebSocket();

// 连接成功回调
wsClient.onConnected = () => {
    console.log('🎉 已连接到LightLink Station');
    // 可以在这里执行连接成功后的初始化操作
};

// 启动连接
wsClient.connect();
```

## React Hook 示例

```javascript
import { useEffect, useState, useRef } from 'react';

function useWebSocket(url = 'ws://localhost:5000/ws') {
    const [isConnected, setIsConnected] = useState(false);
    const [devices, setDevices] = useState({});
    const wsRef = useRef(null);

    useEffect(() => {
        const ws = new WebSocket(url);
        wsRef.current = ws;

        ws.onopen = () => {
            setIsConnected(true);
        };

        ws.onclose = () => {
            setIsConnected(false);
            // 自动重连
            setTimeout(() => {
                if (wsRef.current === ws) {
                    useWebSocket(url);
                }
            }, 5000);
        };

        ws.onmessage = (event) => {
            const data = JSON.parse(event.data);
            
            switch (data.update_type) {
                case 'light_state':
                    setDevices(prev => ({
                        ...prev,
                        [data.device_sn]: {
                            ...prev[data.device_sn],
                            light: data.data.light
                        }
                    }));
                    break;
                    
                case 'screen_state':
                    setDevices(prev => ({
                        ...prev,
                        [data.device_sn]: {
                            ...prev[data.device_sn],
                            screen: data.data.screen
                        }
                    }));
                    break;
                    
                case 'sensor_data':
                    setDevices(prev => ({
                        ...prev,
                        [data.device_sn]: {
                            ...prev[data.device_sn],
                            sensors: data.data.sensors
                        }
                    }));
                    break;
                    
                default:
                    break;
            }
        };

        return () => {
            ws.close();
        };
    }, [url]);

    return { isConnected, devices };
}

// 使用示例
function DeviceDashboard() {
    const { isConnected, devices } = useWebSocket();

    return (
        <div>
            <div>连接状态: {isConnected ? '🟢 在线' : '🔴 离线'}</div>
            {Object.entries(devices).map(([deviceSn, device]) => (
                <div key={deviceSn}>
                    <h3>{device.name || deviceSn}</h3>
                    <p>温度: {device.sensors?.temperature}°C</p>
                    <p>灯光: {device.light?.isOn ? '开启' : '关闭'}</p>
                </div>
            ))}
        </div>
    );
}
```

## 错误处理

### 连接错误处理
```javascript
ws.onerror = (error) => {
    console.error('WebSocket错误:', error);
    // 显示用户友好的错误提示
    showToast('网络连接异常，请检查网络设置');
};
```

### 消息解析错误
```javascript
ws.onmessage = (event) => {
    try {
        const data = JSON.parse(event.data);
        // 验证消息格式
        if (!data.type || !data.device_sn) {
            console.warn('无效的消息格式:', data);
            return;
        }
        handleMessage(data);
    } catch (error) {
        console.error('消息解析失败:', error);
    }
};
```

## 调试工具

项目根目录提供了 `App/static/websocket_simple_test.html` 文件，可以直接在浏览器中打开进行 WebSocket 连接测试。

## 常见问题

1. **连接失败**：检查服务器是否启动，端口是否正确
2. **消息延迟**：检查网络连接，确认设备在线状态
3. **消息丢失**：实现消息确认机制，添加重试逻辑
4. **跨域问题**：确保服务器配置了正确的 CORS 设置

## 最佳实践

1. **心跳机制**：定期发送心跳包保持连接
2. **断线重连**：实现自动重连逻辑
3. **消息队列**：离线时缓存消息，重连后同步
4. **状态管理**：使用状态管理库（如 Redux、Vuex）统一管理设备状态
5. **错误边界**：添加错误边界处理组件崩溃

## 联系支持

如有问题，请查看项目文档或提交 issue。