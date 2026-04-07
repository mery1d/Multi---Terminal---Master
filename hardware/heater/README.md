# 智能取暖炉硬件

智能取暖炉硬件是一个基于ESP32开发的智能取暖设备，支持温度控制、安全监测和远程管理。

## 项目概述

本项目是智能设备控制系统的硬件部分，专门用于控制智能取暖炉设备。它基于ESP32微控制器开发，集成了温度控制、安全监测和用户交互功能，实现了取暖炉的智能控制和远程管理。

## 功能特性

- **温度控制**：支持设定目标温度和自动调节
- **安全监测**：监测室内温度、燃气泄漏和一氧化碳浓度
- **用户交互**：支持按键控制和显示屏显示
- **WiFi配网**：支持一键配网功能
- **MQTT通信**：与后端服务器通过MQTT协议通信
- **离线优先**：在网络断开时仍能本地控制设备
- **红外遥控**：支持红外遥控器控制

## 技术栈

- **Arduino框架**：嵌入式开发框架
- **ESP32**：微控制器
- **MQTT客户端**：设备通信
- **DHT11**：温湿度传感器
- **TFT_eSPI**：显示屏库
- **IRremote**：红外遥控库
- **PlatformIO**：硬件开发环境

## 硬件组成

- **ESP32开发板**：主控制器
- **DHT11温湿度传感器**：环境监测
- **TFT显示屏**：状态显示
- **按键**：本地操作
- **红外接收头**：接收红外遥控信号
- **燃气传感器**：安全监测
- **加热元件**：取暖功能

## 目录结构

```
heater/
├── include/            # 头文件
│   ├── Hardware/       # 硬件相关头文件
│   ├── Network/        # 网络相关头文件
│   ├── Config/         # 配置头文件
│   └── DhtWeatherTimer/ # 温湿度采集头文件
├── src/                # 源代码
│   ├── Hardware/       # 硬件控制代码
│   ├── Network/        # 网络通信代码
│   ├── DhtWeatherTimer/ # 温湿度采集代码
│   ├── Callback/       # 回调函数
│   └── main.cpp        # 主文件
├── lib/                # 库文件
├── test/               # 测试文件
├── platformio.ini      # PlatformIO配置
└── README.md           # 项目说明
```

## 核心功能模块

### 1. 温度控制模块
- **SmartTemperatureController.h/cpp**：智能温度控制逻辑
- **支持目标温度设定**：用户可设定期望温度
- **支持自动调节**：根据当前温度自动调节加热功率

### 2. 安全监测模块
- **GasSensor.h/cpp**：燃气传感器驱动
- **DHT11Sensor.h/cpp**：温湿度传感器驱动
- **支持燃气泄漏检测**：监测燃气浓度
- **支持温度异常检测**：防止过热

### 3. 显示屏模块
- **IPS240.h/cpp**：显示屏控制
- **支持文本显示**：显示设备状态和温度数据
- **支持简单图形**：显示图标和状态指示

### 4. 网络通信模块
- **WiFiProvision.h/cpp**：WiFi配网功能
- **Mqtt.h/cpp**：MQTT通信功能
- **BlinkerHandler.h/cpp**：第三方平台集成

### 5. 按键控制模块
- **Button.h/cpp**：按键扫描和处理
- **ButtonManager.h/cpp**：按键管理
- **支持短按和长按**：实现不同功能

### 6. 红外遥控模块
- **IRCtrl.h/cpp**：红外遥控处理
- **支持学习功能**：学习其他遥控器的信号

## 快速开始

### 前置要求
- PlatformIO
- ESP32开发板
- 相关硬件组件

### 安装步骤
1. 在PlatformIO中打开项目
2. 配置必要的设置（WiFi、MQTT代理等）
3. 构建并上传固件到设备

## 配置说明

### WiFi配置
在 `Network/WiFiProvision.h` 文件中配置WiFi相关参数：

```cpp
// WiFi配网参数
#define WIFI_AP_SSID "Heater-AP"
#define WIFI_AP_PASSWORD "12345678"
```

### MQTT配置
在 `Network/Mqtt.h` 文件中配置MQTT相关参数：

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
4. **数据采集**：定期采集温度、湿度和燃气浓度数据
5. **状态更新**：通过MQTT向服务器发送状态
6. **命令处理**：接收并执行服务器发送的控制命令
7. **本地控制**：处理按键操作和本地控制逻辑
8. **安全监测**：监测环境参数，确保安全运行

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
    "heater": {
      "power": true,
      "target_temperature": 25,
      "current_temperature": 23.5,
      "mode": "auto"
    },
    "environment": {
      "temperature": 23.5,
      "humidity": 50,
      "gas_level": 0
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
    "heater": {
      "power": true,
      "target_temperature": 26,
      "mode": "auto"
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
- 查看显示屏显示的状态
- 使用MQTT客户端监控通信

## 常见问题

### 1. 设备无法连接WiFi
- 检查WiFi密码是否正确
- 检查WiFi信号强度
- 尝试重置设备并重新配网

### 2. MQTT连接失败
- 检查MQTT代理地址是否正确
- 检查网络连接
- 检查MQTT用户名和密码

### 3. 温度控制异常
- 检查温度传感器连接
- 检查加热元件是否正常
- 尝试校准温度传感器

### 4. 安全警报
- 检查燃气传感器连接
- 检查室内通风情况
- 如有必要，联系专业人员检查燃气设备

## 贡献指南

欢迎贡献！请随时提交Pull Request。

### 提交规范
- 提交信息清晰明了
- 功能模块分开提交
- 包含必要的测试

## 许可证

本项目采用MIT许可证。
