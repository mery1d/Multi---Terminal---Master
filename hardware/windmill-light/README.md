# 风车灯硬件

风车灯硬件是一个基于ESP32-C3开发的智能风车灯设备，支持灯光控制、旋转速度调节和远程管理。

## 项目概述

本项目是智能设备控制系统的硬件部分，专门用于控制风车灯设备。它基于ESP32-C3微控制器开发，集成了灯光控制、电机控制和用户交互功能，实现了风车灯的智能控制和远程管理。

## 功能特性

- **风车控制**：支持旋转速度调节和方向控制
- **灯光控制**：支持灯光开关、亮度调节和颜色控制
- **用户交互**：支持按键控制和旋转编码器调节
- **WiFi配网**：支持一键配网功能
- **BLE通信**：支持蓝牙低功耗通信
- **MQTT通信**：与后端服务器通过MQTT协议通信
- **离线优先**：在网络断开时仍能本地控制设备

## 技术栈

- **Arduino框架**：嵌入式开发框架
- **ESP32-C3**：微控制器
- **MQTT客户端**：设备通信
- **BLE库**：蓝牙低功耗通信
- **L298N**：电机驱动
- **PlatformIO**：硬件开发环境

## 硬件组成

- **ESP32-C3开发板**：主控制器
- **L298N电机驱动**：控制风车旋转
- **LED灯**：灯光效果
- **按键**：本地操作
- **旋转编码器**：调节参数

## 目录结构

```
windmill-light/
├── include/            # 头文件
│   ├── Hardware/       # 硬件相关头文件
│   │   ├── Communication/ # 通信相关头文件
│   │   ├── Core/       # 核心功能头文件
│   │   └── Input/      # 输入设备头文件
│   └── Log/            # 日志相关头文件
├── src/                # 源代码
│   ├── Hardware/       # 硬件控制代码
│   │   ├── Communication/ # 通信相关代码
│   │   ├── Core/       # 核心功能代码
│   │   └── Input/      # 输入设备代码
│   └── main.cpp        # 主文件
├── lib/                # 库文件
├── platformio.ini      # PlatformIO配置
└── README.md           # 项目说明
```

## 核心功能模块

### 1. 风车控制模块
- **WindmillLight.h/cpp**：风车灯控制逻辑
- **L298N.h/cpp**：电机驱动控制
- **支持速度调节**：实现不同旋转速度
- **支持方向控制**：实现正转和反转

### 2. 灯光控制模块
- **WindmillLight.h/cpp**：灯光控制逻辑
- **支持PWM调光**：实现亮度调节
- **支持RGB控制**：实现颜色调节

### 3. 输入控制模块
- **Button.h/cpp**：按键扫描和处理
- **ButtonManager.h/cpp**：按键管理
- **RotaryEncoder.h/cpp**：旋转编码器驱动
- **RotaryEncoderManager.h/cpp**：旋转编码器管理

### 4. 通信模块
- **APControl.h/cpp**：WiFi配网功能
- **BLEControl.h/cpp**：蓝牙低功耗通信
- **支持MQTT通信**：与后端服务器通信
- **支持BLE通信**：与手机等设备直接通信

## 快速开始

### 前置要求
- PlatformIO
- ESP32-C3开发板
- 相关硬件组件

### 安装步骤
1. 在PlatformIO中打开项目
2. 配置必要的设置（WiFi、MQTT代理等）
3. 构建并上传固件到设备

## 配置说明

### WiFi配置
在 `Hardware/Communication/APControl.h` 文件中配置WiFi相关参数：

```cpp
// WiFi配网参数
#define WIFI_AP_SSID "Windmill-AP"
#define WIFI_AP_PASSWORD "12345678"
```

### MQTT配置
在相应的配置文件中配置MQTT相关参数：

```cpp
// MQTT配置
#define MQTT_BROKER "localhost"
#define MQTT_PORT 1883
#define MQTT_USERNAME "admin"
#define MQTT_PASSWORD "password"
```

## 工作流程

1. **设备启动**：初始化硬件组件和系统
2. **WiFi配网**：如果未配置WiFi，进入配网模式
3. **MQTT连接**：连接到MQTT代理
4. **BLE初始化**：启动蓝牙低功耗服务
5. **状态更新**：通过MQTT向服务器发送状态
6. **命令处理**：接收并执行服务器发送的控制命令
7. **本地控制**：处理按键和旋转编码器操作

## 通信协议

### MQTT主题
- **设备状态上报**：`devices/{device_sn}/status`
- **设备控制命令**：`devices/{device_sn}/control`
- **设备事件**：`devices/{device_sn}/events`

### 消息格式

#### 状态上报
```json
{
  "type": "status",
  "data": {
    "windmill": {
      "power": true,
      "speed": 50,
      "direction": "clockwise"
    },
    "light": {
      "power": true,
      "brightness": 80,
      "color": "#FF0000"
    },
    "device": {
      "online": true,
      "battery": 100
    }
  },
  "timestamp": 1620000000
}
```

#### 控制命令
```json
{
  "type": "control",
  "data": {
    "windmill": {
      "power": true,
      "speed": 75,
      "direction": "clockwise"
    },
    "light": {
      "power": true,
      "brightness": 100,
      "color": "#00FF00"
    }
  },
  "timestamp": 1620000000
}
```

## 开发指南

### 代码规范
- 遵循Arduino代码风格
- 使用驼峰命名法
- 函数和变量命名清晰明了
- 添加必要的注释

### 调试技巧
- 使用串口调试
- 使用MQTT客户端监控通信
- 使用BLE调试工具测试蓝牙通信

## 常见问题

### 1. 设备无法连接WiFi
- 检查WiFi密码是否正确
- 检查WiFi信号强度
- 尝试重置设备并重新配网

### 2. MQTT连接失败
- 检查MQTT代理地址是否正确
- 检查网络连接
- 检查MQTT用户名和密码

### 3. 风车不旋转
- 检查电机连接
- 检查电机驱动电路
- 检查电源供应

### 4. 灯光不亮
- 检查LED连接
- 检查灯光控制电路
- 检查电源供应

## 贡献指南

欢迎贡献！请随时提交Pull Request。

### 提交规范
- 提交信息清晰明了
- 功能模块分开提交
- 包含必要的测试

## 许可证

本项目采用MIT许可证。
