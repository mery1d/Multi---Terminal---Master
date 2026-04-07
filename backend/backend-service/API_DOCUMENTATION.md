# LightLinkStation API 接口文档

## 项目概述
LightLinkStation 是一个基于 Flask 的智能家居控制系统，提供设备控制、状态查询、数据上报等功能。

## 📋 接口总览

### 认证接口
- **登录** - POST /api/auth/login
- **注册** - POST /api/auth/register
- **退出** - POST /api/auth/logout
- **验证码** - POST /api/auth/captcha
- **删除账户** - DELETE /api/auth/delete
- **刷新Token** - POST /api/auth/refresh
- **修改密码** - PUT /api/auth/password

### 设备管理接口
- **获取设备列表** - GET /api/devices
- **获取设备详情** - GET /api/device (基于device_sn参数)
- **获取设备详情** - GET /api/device/<int:device_id> (基于设备ID)
- **更新设备信息** - PUT /api/device/<int:device_id>
- **删除设备** - DELETE /api/device/<int:device_id>
- **生成绑定码** - POST /api/device/bind
- **检查绑定状态** - GET /api/device/bind/status
- **设备解绑** - POST /api/device/unbind
- **设备远程解绑** - POST /api/device/unbind/remote

### 控制接口
- **灯光控制** - POST /api/device/light/control
- **屏幕控制** - POST /api/device/screen/control
- **设备控制** - POST /api/device/control
- **批量控制** - POST /api/control/batch
- **获取传感器数据** - GET /api/device/sensor
- **获取传感器历史数据** - GET /api/device/sensor/history
- **获取设备最新数据** - GET /api/device/latest
- **获取设备历史数据** - GET /api/device/history
- **获取设备全量数据** - GET /api/device/all
- **设备状态查询** - GET /api/device/status

### 更新接口
- **灯光状态更新** - POST /api/device/light/update
- **屏幕状态更新** - POST /api/device/screen/update
- **传感器数据更新** - POST /api/device/sensor/update
- **全量数据更新** - POST /api/device/all/update

### 用户中心接口
- **用户主页** - GET /api/user/homepage
- **用户资料** - GET /api/user/profile
- **用户统计** - GET /api/user/stats
- **用户详情** - GET /api/user/profile/detail
- **用户设置** - GET /api/user/settings
- **用户资料** - GET/PUT /api/user/me
- **偏好设置** - GET/PUT /api/user/preferences
- **通知设置** - GET/POST /api/user/notifications
- **用户仪表板** - GET /api/user/dashboard

### 系统接口
- **系统信息** - GET /api/system/info
- **系统配置** - GET/PUT /api/system/config
- **系统日志** - GET/DELETE /api/system/logs
- **健康检查** - GET /api/system/health
- **备份管理** - GET/POST /api/system/backup

## 🔐 认证接口

### 用户登录
**接口地址**: `POST /api/auth/login`

**请求格式**:
```json
{
  "email": "user@example.com",
  "password": "password123"
}
```

**响应格式**:
```json
{
  "code": 200,
  "message": "登录成功！",
  "data": {
    "user_id": 1,
    "username": "testuser",
    "email": "user@example.com",
    "token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...",
    "mqtt_subscribed": true,
    "device_count": 1
  }
}
```

### 用户注册
**接口地址**: `POST /api/auth/register`

**请求格式**:
```json
{
  "username": "newuser",
  "email": "new@example.com",
  "password": "newpassword123",
  "captcha": "123456"
}
```

### 获取验证码
**接口地址**: `POST /api/auth/captcha`

**请求格式**:
```json
{
  "email": "new@example.com"
}
```

**响应格式**:
```json
{
  "code": 200,
  "message": "验证码发送成功",
  "data": {
    "email": "new@example.com",
    "expires_in": 300
  }
}
```

### 退出登录
**接口地址**: `POST /api/auth/logout`

**请求头**: `Authorization: Bearer <token>`

## 🔧 设备管理接口

### 生成设备绑定码
**接口地址**: `POST /api/device/bind`

**请求头**: `Authorization: Bearer <token>`

**请求格式**:
```json
{
  "device_name": "我的台灯"
}
```

**响应格式**:
```json
{
  "code": 200,
  "message": "绑定码生成成功",
  "data": {
    "bind_code": "ABC123",
    "expires_in": 300,
    "device_name": "我的台灯"
  }
}
```

### 检查绑定状态
**接口地址**: `GET /api/device/bind/status`

**请求头**: `Authorization: Bearer <token>`

**查询参数**:
- `bind_code`: 绑定码

**响应格式**:
```json
{
  "code": 200,
  "message": "绑定状态查询成功",
  "data": {
    "status": "bound",
    "device_sn": "ESP8266_001",
    "device_name": "我的台灯"
  }
}
```

### 设备解绑
**接口地址**: `POST /api/device/unbind`

**请求头**: `Authorization: Bearer <token>`

**请求格式**:
```json
{
  "device_sn": "ESP8266_001"
}
```

**响应格式**:
```json
{
  "code": 200,
  "message": "设备解绑成功"
}
```

### 设备远程解绑
**接口地址**: `POST /api/device/unbind/remote`

**请求头**: `Authorization: Bearer <token>`

**请求格式**:
```json
{
  "device_sn": "ESP8266_001"
}
```

**MQTT主题**: `device/{device_sn}/device/unbind`

**MQTT消息**:
```json
{"cmd": "unbind"}
```

### 设备状态查询
**接口地址**: `GET /api/device/status`

**请求头**: `Authorization: Bearer <token>`

**响应格式**:
```json
{
  "code": 200,
  "message": "设备状态查询成功",
  "data": {
    "device_sn": "ESP8266_001",
    "is_online": true,
    "last_seen": "2024-01-15 10:30:00",
    "signal_strength": -45
  }
}
```

### 获取设备列表
**接口地址**: `GET /api/devices`

**请求头**: `Authorization: Bearer <token>`

**说明**: 获取当前用户绑定的所有设备列表，包含设备基本信息和在线状态

**响应格式**:
```json
{
  "code": 200,
  "message": "设备列表查询成功",
  "data": {
    "devices": [
      {
        "id": 1,
        "device_id": "ESP8266_001",
        "device_name": "我的台灯",
        "device_type": "light",
        "device_mac": "A1:B2:C3:D4:E5:F6",
        "status": "online",
        "last_online": "2024-01-15 10:30:00",
        "created_at": "2024-01-10 15:20:00"
      },
      {
        "id": 2,
        "device_id": "ESP8266_002",
        "device_name": "卧室屏幕",
        "device_type": "screen",
        "device_mac": "B2:C3:D4:E5:F6:G7",
        "status": "offline",
        "last_online": "2024-01-14 20:15:00",
        "created_at": "2024-01-12 09:10:00"
      }
    ],
    "total": 2
  }
}
```

**字段说明**:
- `id`: 设备数据库ID
- `device_id`: 设备序列号（唯一标识）
- `device_name`: 用户自定义设备名称
- `device_type`: 设备类型（light/screen/sensor等）
- `device_mac`: 设备MAC地址
- `status`: 在线状态（online/offline）
- `last_online`: 最后在线时间
- `created_at`: 设备创建时间

### 获取设备详情（基于设备ID）
**接口地址**: `GET /api/device/<device_id>`

**请求头**: `Authorization: Bearer <token>`

**路径参数**:
- `device_id`: 设备数据库ID（不是设备序列号）

**响应格式**:
```json
{
  "code": 200,
  "message": "设备详情查询成功",
  "data": {
    "device": {
      "id": 1,
      "device_sn": "ESP8266_001",
      "device_name": "我的台灯",
      "device_type": "light",
      "device_mac": "A1:B2:C3:D4:E5:F6",
      "status": "online",
      "last_online": "2024-01-15 10:30:00",
      "created_at": "2024-01-10 15:20:00",
      "state": {
        "device_name": "我的台灯",
        "device_type": "light",
        "device_mac": "A1:B2:C3:D4:E5:F6",
        "online": true,
        "last_seen": "2024-01-15 10:30:00",
        "created_at": "2024-01-10 15:20:00",
        "light_state": {
          "power": true,
          "brightness": 75,
          "mode": "breathing",
          "color": "#FFFFFF"
        }
      }
    }
  }
}
```

### 获取设备详情（基于设备SN）
**接口地址**: `GET /api/device` 或 `GET /api/device?device_sn={设备SN}`

**支持格式**: 
- ✅ **JSON格式** (推荐ApiFox使用)
- ✅ **URL查询参数** 
- ✅ **表单数据**

**请求头**: `Authorization: Bearer <token>`

**请求示例**:
```json
// JSON格式 (Body - raw - JSON)
{
  "device_sn": "ESP8266_ECFABCD4FBB2"
}

// URL参数格式
GET /api/device?device_sn=ESP8266_ECFABCD4FBB2
```

**响应格式**:
```json
{
  "code": 200,
  "message": "设备详情获取成功",
  "data": {
    "id": 1,
    "device_sn": "ESP8266_ECFABCD4FBB2",
    "device_name": "光联小站",
    "device_type": "light",
    "device_mac": "",
    "status": "online",
    "last_seen": "2025-09-09T20:59:36",
    "created_at": null,
    "state": {
      "online": true,
      "last_seen": "2025-09-09T20:59:36",
      "light_status": "off",
      "brightness": 100,
      "color": "#FFFFFF",
      "temperature": 3000,
      "mode": "normal",
      "sensors": {
        "temperature": 25.0,
        "humidity": 50.0,
        "light_level": 100
      },
      "device_name": "光联小站",
      "device_type": "light"
    },
    "config": {}
  }
}
```

**字段说明**:
| 字段名 | 类型 | 说明 |
|--------|------|------|
| `id` | integer | 数据库设备ID |
| `device_sn` | string | 设备序列号 |
| `device_name` | string | 设备名称 |
| `device_type` | string | 设备类型(light/monitor/screen) |
| `device_mac` | string | 设备MAC地址 |
| `status` | string | 在线状态(online/offline) |
| `last_seen` | string | 最后在线时间(ISO 8601格式) |
| `state` | object | 设备实时状态 |
| `state.light_status` | string | 灯光开关状态 |
| `state.brightness` | integer | 亮度值(0-100) |
| `state.color` | string | 颜色值(HEX) |
| `state.temperature` | integer | 色温值(K) |
| `state.sensors` | object | 传感器数据 |
| `config` | object | 设备配置信息 |

### 更新设备信息（基于设备SN）
**接口地址**: `PUT /api/device`

**支持格式**: JSON格式（推荐ApiFox使用）

**请求头**: 
- `Authorization: Bearer <token>`
- `Content-Type: application/json`

**请求格式**:
```json
{
  "device_sn": "ESP8266_ECFABCD4FBB2",
  "device_name": "新的设备名称"
}
```

**参数说明**:
- `device_sn`: 设备序列号（必需）
- `device_name`: 设备名称（可选，1-50个字符）

**响应格式**:
```json
{
  "code": 200,
  "message": "设备信息更新成功",
  "data": {
    "device_sn": "ESP8266_ECFABCD4FBB2",
    "device_name": "新的设备名称",
    "device_type": "light",
    "status": "online"
  }
}
```

### 删除设备（基于设备SN）
**接口地址**: `DELETE /api/device`

**支持格式**: JSON格式（推荐ApiFox使用）

**请求头**: 
- `Authorization: Bearer <token>`
- `Content-Type: application/json`

**请求格式**:
```json
{
  "device_sn": "ESP8266_ECFABCD4FBB2"
}
```

**参数说明**:
- `device_sn`: 设备序列号（必需）

**说明**: 完全删除设备记录，慎用

**响应格式**:
```json
{
  "code": 200,
  "message": "设备删除成功"
}
```

### 设备解绑（基于设备SN）
**接口地址**: `DELETE /api/device/unbind`

**支持格式**: JSON格式（推荐ApiFox使用）

**请求头**: 
- `Authorization: Bearer <token>`
- `Content-Type: application/json`

**请求格式**:
```json
{
  "device_sn": "ESP8266_ECFABCD4FBB2"
}
```

**参数说明**:
- `device_sn`: 设备序列号（必需）

**说明**: 解除设备与用户的绑定关系，保留设备记录

**响应格式**:
```json
{
  "code": 200,
  "message": "设备解绑成功"
}
```

## 💡 灯光控制接口

### 控制灯光
**接口地址**: `POST /api/device/light/control`

**请求头**: `Authorization: Bearer <token>`

**请求格式**:
```json
{
  "power": true,           // 开关状态 (可选)
  "brightness": 75,        // 亮度 0-100 (可选)
  "mode": "breathing"      // 模式: normal/breathing/rainbow/strobe (可选)
}
```

**MQTT主题**: `device/{device_sn}/light/control`

**MQTT消息格式**:
```json
{
  "Light_state": 1,
  "BrightnessPercent": 75,
  "Mode": 2
}
```

**响应格式**:
```json
{
  "code": 200,
  "message": "灯光控制命令发送成功",
  "data": {
    "device_sn": "ESP8266_001",
    "command": {
      "Light_state": 1,
      "BrightnessPercent": 75,
      "Mode": 2
    }
  }
}
```

### 请求灯光状态更新
**接口地址**: `POST /api/device/light/update`

**请求头**: `Authorization: Bearer <token>`

**MQTT主题**: `device/{device_sn}/light/update`

**MQTT消息**:
```json
{"request": "light_status"}
```

## 📱 屏幕控制接口

### 控制屏幕
**接口地址**: `POST /api/device/screen/control`

**请求头**: `Authorization: Bearer <token>`

**请求格式**:
```json
{
  "brightness": 80,        // 亮度 0-100 (可选)
  "dim_time_s": 60,        // 自动调光时间(秒) (可选)
  "off_time_s": 120        // 自动关闭时间(秒) (可选)
}
```

**MQTT主题**: `device/{device_sn}/screen/control`

**MQTT消息格式**:
```json
{
  "brightness": 80,
  "dim_time_s": 60,
  "off_time_s": 120
}
```

### 请求屏幕状态更新
**接口地址**: `POST /api/device/screen/update`

**请求头**: `Authorization: Bearer <token>`

**MQTT主题**: `device/{device_sn}/screen/update`

**MQTT消息**:
```json
{"request": "screen_status"}
```

## 🌡️ 温湿度传感器接口

### 获取温湿度传感器实时数据
**接口地址**: `GET /api/device/sensor`

**请求头**: `Authorization: Bearer <token>`

**说明**: 通过token自动识别用户设备，无需手动提供设备ID

**响应格式**:
```json
{
  "code": 200,
  "message": "温湿度传感器数据获取成功",
  "data": {
    "device_sn": "ESP8266_001",
    "device_name": "智能温湿度传感器",
    "sensor_type": "温湿度传感器",
    "data": {
      "temperature": 25.6,
      "humidity": 58.3,
      "timestamp": 1642248600
    }
  }
}
```

### 获取温湿度传感器历史数据
**接口地址**: `GET /api/device/sensor/history`

**请求头**: `Authorization: Bearer <token>`

**说明**: 通过token自动识别用户设备，返回温湿度历史数据

**查询参数**:
- `start_time`: 开始时间戳 (可选，默认1小时前)
- `end_time`: 结束时间戳 (可选，默认当前时间)
- `limit`: 返回条数限制，默认20条，最大100条

**响应格式**:
```json
{
  "code": 200,
  "message": "温湿度传感器历史数据获取成功",
  "data": {
    "device_sn": "ESP8266_001",
    "device_name": "智能温湿度传感器",
    "query_range": {
      "start_time": 1642245000,
      "end_time": 1642248600,
      "data_points": 12,
      "interval_seconds": 300
    },
    "history_data": [
      {
        "temperature": 24.8,
        "humidity": 56.2,
        "timestamp": 1642248600
      },
      {
        "temperature": 25.1,
        "humidity": 57.1,
        "timestamp": 1642248300
      }
    ]
  }
}
```

### 请求传感器数据更新
**接口地址**: `POST /api/device/sensor/update`

**请求头**: `Authorization: Bearer <token>`

**MQTT主题**: `device/{device_sn}/sensor/update`

**MQTT消息**:
```json
{"request": "sensor_data"}
```

## 🔄 批量控制接口

### 批量控制多个设备
**接口地址**: `POST /api/device/batch/control`

**请求头**: `Authorization: Bearer <token>`

**请求格式**:
```json
{
  "commands": [
    {
      "device_sn": "ESP8266_001",
      "type": "light",
      "power": true,
      "brightness": 75
    },
    {
      "device_sn": "ESP8266_002", 
      "type": "screen",
      "brightness": 80
    }
  ]
}
```

## 📊 全量数据接口

### 请求全量数据更新
**接口地址**: `POST /api/device/all/update`

**请求头**: `Authorization: Bearer <token>`

**MQTT主题**: `device/{device_sn}/all/data/update`

**MQTT消息**:
```json
{"request": "all_data"}
```

**响应数据包含**:
- 灯光状态
- 屏幕状态
- 传感器数据
- 设备心跳信息

## 🔍 完整接口清单

### 认证相关
| 方法 | 路径 | 描述 |
|------|------|------|
| POST | /api/auth/login | 用户登录 |
| POST | /api/auth/register | 用户注册 |
| POST | /api/auth/logout | 退出登录 |
| POST | /api/auth/captcha | 获取验证码 |
| DELETE | /api/auth/delete | 删除账户 |
| POST | /api/auth/refresh | 刷新Token |
| PUT | /api/auth/password | 修改密码 |

### 设备管理
| 方法 | 路径 | 描述 |
|------|------|------|
| GET | /api/devices | 获取设备列表 |
| GET | /api/device | 获取设备详情（基于device_sn参数） |
| GET | /api/device/<int:device_id> | 获取设备详情（基于设备ID） |
| PUT | /api/device/<int:device_id> | 更新设备信息 |
| DELETE | /api/device/<int:device_id> | 删除设备 |
| POST | /api/device/bind | 生成绑定码 |
| GET | /api/device/bind/status | 检查绑定状态 |
| POST | /api/device/unbind | 设备解绑 |
| POST | /api/device/unbind/remote | 设备远程解绑 |

### 设备控制
| 方法 | 路径 | 描述 |
|------|------|------|
| POST | /api/device/light/control | 灯光控制 |
| POST | /api/device/screen/control | 屏幕控制 |
| POST | /api/device/control | 通用设备控制 |
| POST | /api/control/batch | 批量设备控制 |

### 数据查询
| 方法 | 路径 | 描述 |
|------|------|------|
| GET | /api/device/status | 设备状态查询 |
| GET | /api/device/sensor | 传感器实时数据 |
| GET | /api/device/sensor/history | 传感器历史数据 |
| GET | /api/device/latest | 设备最新数据 |
| GET | /api/device/history | 设备历史数据 |
| GET | /api/device/all | 设备全量数据 |

### 数据更新
| 方法 | 路径 | 描述 |
|------|------|------|
| POST | /api/device/light/update | 灯光状态更新 |
| POST | /api/device/screen/update | 屏幕状态更新 |
| POST | /api/device/sensor/update | 传感器数据更新 |
| POST | /api/device/all/update | 全量数据更新 |

### 实时监控
| 方法 | 路径 | 描述 |
|------|------|------|
| GET | /api/realtime/devices | 实时设备数据 |
| GET | /api/realtime/history | 历史监控数据 |
| GET | /api/realtime/statistics | 设备统计数据 |
| GET | /api/realtime/alerts | 告警信息 |
| GET | /api/realtime/stream | 实时数据流 |

### 用户中心
| 方法 | 路径 | 描述 |
|------|------|------|
| GET | /api/user/homepage | 用户主页 |
| GET | /api/user/profile | 用户资料 |
| GET | /api/user/stats | 用户统计 |
| GET/PUT | /api/user/me | 用户资料管理 |
| GET/PUT | /api/user/preferences | 偏好设置 |
| GET/POST | /api/user/notifications | 通知设置 |
| GET | /api/user/dashboard | 用户仪表板 |

### 系统管理
| 方法 | 路径 | 描述 |
|------|------|------|
| GET | /api/system/info | 系统信息 |
| GET/PUT | /api/system/config | 系统配置 |
| GET/DELETE | /api/system/logs | 系统日志 |
| GET | /api/system/health | 健康检查 |
| GET/POST | /api/system/backup | 备份管理 |

## 🔍 MQTT主题完整列表

### 控制主题
```
device/{device_sn}/light/control      # 灯光控制
device/{device_sn}/screen/control     # 屏幕控制
device/{device_sn}/device/unbind      # 设备解绑
```

### 更新主题
```
device/{device_sn}/light/update       # 灯光状态更新
device/{device_sn}/screen/update      # 屏幕状态更新
device/{device_sn}/sensor/update      # 传感器数据更新
device/{device_sn}/all/data/update    # 全量数据更新
```

### 状态上报主题
```
device/{device_sn}/light/state        # 灯光状态上报
device/{device_sn}/screen/state       # 屏幕状态上报
device/{device_sn}/sensor/data        # 传感器数据上报
device/{device_sn}/all/data/report    # 全量数据上报
device/{device_sn}/device/heartbeat   # 设备心跳
```

## 🧪 使用示例

### 1. 完整使用流程

```bash
# 1. 登录获取token
TOKEN=$(curl -s -X POST http://localhost:5000/api/auth/login \
  -H "Content-Type: application/json" \
  -d '{"email":"306859079@qq.com","password":"123456"}' | \
  jq -r '.data.token')

# 2. 获取设备列表
curl -X GET http://localhost:5000/api/devices \
  -H "Authorization: Bearer $TOKEN"

# 3. 生成绑定码
curl -X POST http://localhost:5000/api/device/bind \
  -H "Authorization: Bearer $TOKEN" \
  -H "Content-Type: application/json" \
  -d '{"device_name":"我的台灯"}'

# 4. 获取设备详情（基于设备ID）
curl -X GET http://localhost:5000/api/device/1 \
  -H "Authorization: Bearer $TOKEN"

# 5. 获取设备详情（基于设备SN）
curl -X GET "http://localhost:5000/api/device?device_sn=ESP8266_001" \
  -H "Authorization: Bearer $TOKEN"

# 6. 更新设备名称
curl -X PUT http://localhost:5000/api/device/1 \
  -H "Authorization: Bearer $TOKEN" \
  -H "Content-Type: application/json" \
  -d '{"device_name":"客厅台灯"}'

# 7. 控制灯光
curl -X POST http://localhost:5000/api/device/light/control \
  -H "Authorization: Bearer $TOKEN" \
  -H "Content-Type: application/json" \
  -d '{"power":true,"brightness":75,"mode":"breathing"}'

# 8. 获取传感器数据
curl -X GET http://localhost:5000/api/device/sensor \
  -H "Authorization: Bearer $TOKEN"

# 9. 设备解绑
curl -X POST http://localhost:5000/api/device/unbind \
  -H "Authorization: Bearer $TOKEN" \
  -H "Content-Type: application/json" \
  -d '{"device_sn":"ESP8266_001"}'
```

### 2. Python使用示例

```python
import requests

class LightLinkClient:
    def __init__(self, base_url="http://localhost:5000"):
        self.base_url = base_url
        self.token = None
    
    def login(self, email, password):
        """用户登录"""
        response = requests.post(f"{self.base_url}/api/auth/login", json={
            "email": email,
            "password": password
        })
        data = response.json()
        if data["code"] == 200:
            self.token = data["data"]["token"]
            return True
        return False
    
    def get_device_list(self):
        """获取设备列表"""
        headers = {"Authorization": f"Bearer {self.token}"}
        response = requests.get(
            f"{self.base_url}/api/devices",
            headers=headers
        )
        return response.json()
    
    def get_device_detail(self, device_id):
        """获取设备详情"""
        headers = {"Authorization": f"Bearer {self.token}"}
        response = requests.get(
            f"{self.base_url}/api/device/{device_id}",
            headers=headers
        )
        return response.json()
    
    def update_device(self, device_id, device_name=None, device_type=None):
        """更新设备信息"""
        headers = {"Authorization": f"Bearer {self.token}"}
        data = {}
        if device_name is not None:
            data["device_name"] = device_name
        if device_type is not None:
            data["device_type"] = device_type
        
        response = requests.put(
            f"{self.base_url}/api/device/{device_id}",
            headers=headers,
            json=data
        )
        return response.json()
    
    def delete_device(self, device_id):
        """删除设备"""
        headers = {"Authorization": f"Bearer {self.token}"}
        response = requests.delete(
            f"{self.base_url}/api/device/{device_id}",
            headers=headers
        )
        return response.json()
    
    def unbind_device(self, device_id):
        """解绑设备"""
        headers = {"Authorization": f"Bearer {self.token}"}
        response = requests.delete(
            f"{self.base_url}/api/device/{device_id}/unbind",
            headers=headers
        )
        return response.json()
    
    def control_light(self, power=True, brightness=75, mode="normal"):
        """控制灯光"""
        headers = {"Authorization": f"Bearer {self.token}"}
        response = requests.post(
            f"{self.base_url}/api/device/light/control",
            headers=headers,
            json={"power": power, "brightness": brightness, "mode": mode}
        )
        return response.json()
    
    def get_sensor_data(self):
        """获取传感器数据"""
        headers = {"Authorization": f"Bearer {self.token}"}
        response = requests.get(
            f"{self.base_url}/api/device/sensor",
            headers=headers
        )
        return response.json()

# 使用示例
client = LightLinkClient()
if client.login("306859079@qq.com", "123456"):
    # 获取设备列表
    device_list = client.get_device_list()
    print("设备列表:", device_list)
    
    if device_list["data"]["devices"]:
        device_id = device_list["data"]["devices"][0]["id"]
        
        # 获取设备详情
        device_detail = client.get_device_detail(device_id)
        print("设备详情:", device_detail)
        
        # 更新设备名称
        update_result = client.update_device(device_id, device_name="客厅台灯")
        print("更新结果:", update_result)
    
    # 控制灯光
    result = client.control_light(power=True, brightness=80)
    print("灯光控制结果:", result)
    
    # 获取传感器数据
    sensor_data = client.get_sensor_data()
    print("传感器数据:", sensor_data)
```

## 📊 状态码说明

| 状态码 | 含义 | 说明 |
|--------|------|------|
| 200 | 成功 | 请求处理成功 |
| 400 | 参数错误 | 请求参数格式错误或缺失 |
| 401 | 未授权 | Token无效或已过期 |
| 404 | 资源不存在 | 设备不存在或未绑定 |
| 500 | 服务器错误 | 内部服务器错误 |

## ⚠️ 注意事项

1. **认证要求**: 所有设备控制接口都需要JWT认证
2. **设备绑定**: 用户必须先绑定设备才能进行控制
3. **MQTT连接**: 确保MQTT服务已启动并正常运行
4. **数据验证**: 所有数值参数都有范围限制
   - 亮度: 0-100
   - 温度: 0-50℃
   - 湿度: 20-90%
5. **时间戳**: 所有时间戳使用Unix时间戳格式(秒)

## 🔧 开发环境配置

### 启动服务
```bash
# 启动Flask应用
python app.py
```

## 📱 前端集成

### UniApp集成示例
```javascript
// 封装API调用
class LightLinkAPI {
  constructor(baseURL = 'http://localhost:5000') {
    this.baseURL = baseURL;
    this.token = uni.getStorageSync('token');
  }

  async login(email, password) {
    const res = await uni.request({
      url: `${this.baseURL}/api/auth/login`,
      method: 'POST',
      data: { email, password }
    });
    
    if (res.data.code === 200) {
      this.token = res.data.data.token;
      uni.setStorageSync('token', this.token);
    }
    return res.data;
  }

  async controlLight(params) {
    return await uni.request({
      url: `${this.baseURL}/api/device/light/control`,
      method: 'POST',
      header: {
        'Authorization': `Bearer ${this.token}`,
        'Content-Type': 'application/json'
      },
      data: params
    });
  }
}
```