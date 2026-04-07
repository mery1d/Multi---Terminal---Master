# 风车灯BLE蓝牙通信协议文档

## 1. 项目概述

本项目基于ESP32-C3微控制器，实现了一个具有蓝牙通信功能的风车灯控制系统。通过蓝牙BLE技术，用户可以使用手机App远程控制风车的开关、转速、旋转方向，以及灯的开关和亮度。

### 1.1 功能特点

- **远程控制**：通过手机App远程控制风车和灯的状态
- **实时反馈**：设备状态变化时实时通知App
- **双向通信**：支持App向设备发送控制命令，设备向App发送状态更新
- **稳定性**：基于ESP32-C3的稳定BLE实现

## 2. 蓝牙通信配置

### 2.1 设备信息

| 参数 | 值 | 说明 |
|------|-----|------|
| 设备名称 | WindmillLight | BLE广播名称 |
| 服务UUID | 19B10000-E8F2-537E-4F6C-D104768A1214 | 主服务UUID |
| 特征值UUID | 19B10001-E8F2-537E-4F6C-D104768A1214 | 通信特征值UUID |

### 2.2 特征值属性

- **READ**：允许App读取设备状态
- **WRITE**：允许App向设备发送控制命令
- **NOTIFY**：允许设备主动向App发送状态更新

## 3. 通信数据格式

### 3.1 数据结构

设备 → App：使用二进制格式，确保数据传输效率和可靠性
App → 设备：使用JSON格式，便于命令解析和扩展

### 3.1.1 二进制格式（设备 → App）

为了确保数据传输的效率和可靠性，设备向App发送状态更新时使用二进制格式。

#### 3.1.1.1 二进制数据结构（共8字节）

| 字节索引 | 位7-6 | 位5 | 位4 | 位3 | 位2 | 位1 | 位0 | 说明 |
|---------|-------|-----|-----|-----|-----|-----|-----|------|
| 0 | 保留 | 风车方向 | 灯光开启 | 风车开启 | 保留 | 保留 | 保留 | 布尔状态 |
| 1 | 风车转速（0-100） | 单字节整数 |
| 2 | 灯光亮度（0-100） | 单字节整数 |
| 3-4 | 最大运行时间（分钟） | 双字节整数（大端序） |
| 5 | AP模式状态（0=关闭，1=开启） | 单字节 |
| 6 | 保留 | 单字节 |
| 7 | 校验和（前7字节的异或结果） | 单字节 |

#### 3.1.1.2 编码规则

- **风车开启**：位4（0=关闭，1=开启）
- **灯光开启**：位5（0=关闭，1=开启）
- **风车方向**：位6（0=逆时针，1=顺时针）
- **风车转速**：字节1（0-100）
- **灯光亮度**：字节2（0-100）
- **最大运行时间**：字节3-4（1-120分钟，大端序）
- **AP模式状态**：字节5（0=关闭，1=开启）
- **校验和**：字节7（前7字节的异或结果）

#### 3.1.1.3 解码示例

**Android（Kotlin）**：
```kotlin
private fun decodeStatus(data: ByteArray) {
    if (data.size != 8) return
    
    // 解码布尔状态
    val windmillOn = (data[0].toInt() and 0x10) != 0
    val lightOn = (data[0].toInt() and 0x20) != 0
    val windmillDirection = (data[0].toInt() and 0x40) != 0
    
    // 解码数值
    val windmillSpeed = data[1].toInt()
    val lightBrightness = data[2].toInt()
    val maxRunTime = ((data[3].toInt() and 0xFF) shl 8) or (data[4].toInt() and 0xFF)
    val apMode = data[5].toInt() == 1
    
    // 验证校验和
    val checksum = data[7].toInt()
    var calculatedChecksum = 0
    for (i in 0..6) {
        calculatedChecksum = calculatedChecksum xor (data[i].toInt() and 0xFF)
    }
    
    if (checksum == calculatedChecksum) {
        // 更新UI
        updateUI(windmillOn, lightOn, windmillSpeed, lightBrightness, windmillDirection, maxRunTime, apMode)
    }
}
```

**iOS（Swift）**：
```swift
private func decodeStatus(_ data: Data) {
    guard data.count == 8 else { return }
    
    // 解码布尔状态
    let statusByte = data[0]
    let windmillOn = (statusByte & 0x10) != 0
    let lightOn = (statusByte & 0x20) != 0
    let windmillDirection = (statusByte & 0x40) != 0
    
    // 解码数值
    let windmillSpeed = Int(data[1])
    let lightBrightness = Int(data[2])
    let maxRunTime = (Int(data[3]) << 8) | Int(data[4])
    let apMode = Int(data[5]) == 1
    
    // 验证校验和
    let checksum = Int(data[7])
    var calculatedChecksum = 0
    for i in 0..<7 {
        calculatedChecksum ^= Int(data[i])
    }
    
    if checksum == calculatedChecksum {
        // 更新UI
        updateUI(windmillOn: windmillOn, lightOn: lightOn, windmillSpeed: windmillSpeed, 
                 lightBrightness: lightBrightness, windmillDirection: windmillDirection, 
                 maxRunTime: maxRunTime, apMode: apMode)
    }
}
```

### 3.2 命令类型

#### 3.2.1 控制命令（App → 设备）

用于控制风车和灯的状态。支持完整格式和简化格式，推荐使用简化格式减少通信数据量。

**完整格式**：
```json
{
  "cmd": "control",
  "target": "windmill|light|all",
  "action": "on|off|setSpeed|setBrightness|setDirection|setRunTime",
  "value": 0-100 (或 true/false)
}
```

**简化格式**（推荐）：
```json
{
  "c": "c",
  "t": "w|l|a",
  "a": "o|f|s|b|d|r",
  "v": 0-100 (或 true/false)
}
```

**参数说明**：
- 完整格式：
  - `cmd`：命令类型，固定为"control"
  - `target`：控制目标，可选值：
    - "windmill"：控制风车
    - "light"：控制灯
    - "all"：同时控制风车和灯
    - "ap"：控制WiFi AP模式
  - `action`：操作类型，可选值：
    - "on"：打开
    - "off"：关闭
    - "setSpeed"：设置风车转速（0-100）
    - "setBrightness"：设置灯亮度（0-100）
    - "setDirection"：设置风车方向（true=顺时针，false=逆时针）
    - "setRunTime"：设置最大运行时间（1-120分钟）
  - `value`：操作值，根据action类型不同而不同

- 简化格式：
  - `c`：命令类型，固定为"c"（对应"control"）
  - `t`：控制目标，可选值：
    - "w"：控制风车（对应"windmill"）
    - "l"：控制灯（对应"light"）
    - "a"：同时控制风车和灯（对应"all"）
    - "p"：控制WiFi AP模式（对应"ap"）
  - `a`：操作类型，可选值：
    - "o"：打开（对应"on"）
    - "f"：关闭（对应"off"）
    - "s"：设置风车转速（对应"setSpeed"）
    - "b"：设置灯亮度（对应"setBrightness"）
    - "d"：设置风车方向（对应"setDirection"）
    - "r"：设置最大运行时间（对应"setRunTime"）
  - `v`：操作值，根据action类型不同而不同（对应"value"）

**示例**：
1. 打开风车：
   - 完整格式：`{"cmd":"control","target":"windmill","action":"on"}`
   - 简化格式：`{"c":"c","t":"w","a":"o"}`

2. 设置风车转速为75：
   - 完整格式：`{"cmd":"control","target":"windmill","action":"setSpeed","value":75}`
   - 简化格式：`{"c":"c","t":"w","a":"s","v":75}`

3. 切换风车方向为逆时针：
   - 完整格式：`{"cmd":"control","target":"windmill","action":"setDirection","value":false}`
   - 简化格式：`{"c":"c","t":"w","a":"d","v":false}`

4. 设置最大运行时间为60分钟：
   - 完整格式：`{"cmd":"control","target":"all","action":"setRunTime","value":60}`
   - 简化格式：`{"c":"c","t":"a","a":"r","v":60}`

5. 打开AP模式：
   - 完整格式：`{"cmd":"control","target":"ap","action":"on"}`
   - 简化格式：`{"c":"c","t":"p","a":"o"}`

6. 关闭AP模式：
   - 完整格式：`{"cmd":"control","target":"ap","action":"off"}`
   - 简化格式：`{"c":"c","t":"p","a":"f"}`

#### 3.2.2 状态查询命令（App → 设备）

用于主动查询设备状态。支持完整格式和简化格式。

**完整格式**：
```json
{
  "cmd": "status"
}
```

**简化格式**（推荐）：
```json
{
  "c": "s"
}
```

**参数说明**：
- 完整格式：
  - `cmd`：命令类型，固定为"status"
- 简化格式：
  - `c`：命令类型，固定为"s"（对应"status"）

#### 3.2.3 状态反馈命令（设备 → App）

用于向App反馈设备当前状态。

```json
{
  "cmd": "status",
  "data": {
    "windmillOn": true/false,
    "lightOn": true/false,
    "windmillSpeed": 0-100,
    "lightBrightness": 0-100,
    "windmillDirection": true/false, // true=顺时针, false=逆时针
    "maxRunTime": 1-120, // 分钟
    "apMode": true/false // AP模式状态
  }
}
```

**参数说明**：
- `cmd`：命令类型，固定为"status"
- `data`：状态数据对象，包含以下字段：
  - `windmillOn`：风车开关状态
  - `lightOn`：灯开关状态
  - `windmillSpeed`：风车转速（0-100）
  - `lightBrightness`：灯亮度（0-100）
  - `windmillDirection`：风车旋转方向
  - `maxRunTime`：最大运行时间（分钟）
  - `apMode`：AP模式状态（true=开启，false=关闭）

## 4. 代码实现指南

### 4.1 依赖库

- ArduinoJson：用于JSON解析和序列化
- BLEDevice：ESP32蓝牙库

### 4.2 核心代码结构

1. **BLE服务器初始化**：参考test目录下的main.cpp
2. **特征值回调处理**：处理App发送的命令
3. **状态更新发送**：向App发送设备状态
4. **设备状态管理**：与WindmillLight类交互

### 4.3 双向通信实现

- **App → 设备**：通过WRITE特征值发送控制命令
- **设备 → App**：通过NOTIFY特征值发送状态更新

## 5. 测试方法

### 5.1 设备测试

1. 烧录固件到ESP32-C3
2. 打开串口监视器，观察蓝牙初始化日志
3. 使用手机BLE调试工具（如nRF Connect）扫描并连接设备
4. 发送控制命令，观察设备响应
5. 观察设备状态变化时的主动通知

### 5.2 App开发测试

1. 集成BLE扫描和连接功能
2. 实现控制命令的发送
3. 实现状态更新的接收和解析
4. 测试各种控制场景

## 6. 故障排除

### 6.1 连接问题

- 确保设备处于广播状态
- 检查手机蓝牙是否开启
- 尝试重启设备

### 6.2 通信问题

- 检查JSON格式是否正确
- 确保命令参数符合要求
- 检查设备是否正常运行

## 7. 版本历史

| 版本 | 日期 | 变更内容 |
|------|------|----------|
| 1.0 | 2026-02-11 | 初始版本 |

## 8. 附录

### 8.1 参考代码

- 基础BLE实现：test/main.cpp
- 风车灯控制：src/Hardware/WindmillLight.cpp

### 8.2 联系信息

如有问题，请联系硬件开发人员。
