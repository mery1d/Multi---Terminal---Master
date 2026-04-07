# 智能设备控制后端

智能设备控制后端是一个基于Python Flask开发的服务器应用，用于管理智能设备、处理前端请求和与硬件设备通信。

## 项目概述

本项目是智能设备控制系统的后端部分，负责处理前端请求、管理设备状态、与硬件设备通信以及提供API和WebSocket服务。它是连接前端和硬件的桥梁，确保整个系统的正常运行。

## 功能特性

- **RESTful API**：提供标准化的设备管理接口
- **WebSocket服务**：实现实时通信，确保设备状态及时更新
- **MQTT服务**：用于设备与服务器之间的通信协议
- **用户管理**：用户注册、登录、个人资料管理
- **设备状态监控**：实时监控设备在线状态和运行数据
- **数据缓存**：优化设备状态数据的存储和访问
- **认证与授权**：基于JWT的安全认证机制
- **性能优化**：批量消息处理和连接池管理
- **日志系统**：详细的系统日志和错误处理

## 技术栈

- **Python Flask**：Web框架
- **MySQL/SQLite**：数据库
- **MQTT**：设备通信协议
- **WebSocket**：实时通信
- **JWT**：用户认证
- **SQLAlchemy**：ORM框架
- **AsyncIO**：异步编程

## 目录结构

```
backend-service/
├── App/               # 应用主目录
│   ├── Apis/          # API路由和处理
│   │   ├── Auth/      # 认证相关API
│   │   ├── Control/   # 设备控制API
│   │   ├── Device/    # 设备管理API
│   │   ├── System/    # 系统管理API
│   │   └── User/      # 用户管理API
│   ├── Services/      # 服务层
│   │   ├── mqtt_service.py # MQTT服务
│   │   ├── optimized_websocket_service.py # WebSocket服务
│   │   └── device_service.py # 设备服务
│   ├── Models/        # 数据模型
│   ├── Utils/         # 工具函数
│   ├── Config/        # 配置文件
│   └── Mqtt/          # MQTT相关
├── Docs/              # 文档
├── instance/          # 实例文件
├── migrations/        # 数据库迁移
├── app.py             # 应用入口
├── init_db.py         # 数据库初始化
├── requirements.txt   # 依赖文件
└── API_DOCUMENTATION.md # API文档
```

## 核心功能模块

### 1. API模块
- **认证API**：用户登录、注册、token刷新
- **设备API**：设备管理、状态查询、控制指令
- **用户API**：用户信息管理、权限控制
- **系统API**：系统状态、配置管理

### 2. WebSocket服务
- **实时设备状态更新**：推送设备状态变化
- **消息推送**：向客户端发送通知和消息
- **连接管理**：处理客户端连接和断开
- **性能优化**：批量消息处理和连接池管理

### 3. MQTT服务
- **设备通信**：与硬件设备通过MQTT协议通信
- **消息处理**：处理设备发送的消息
- **命令下发**：向设备发送控制命令

### 4. 设备管理
- **设备注册**：新设备注册和绑定
- **状态监控**：实时监控设备在线状态
- **数据采集**：收集设备运行数据

### 5. 用户管理
- **用户注册**：新用户注册
- **认证授权**：基于JWT的认证机制
- **权限管理**：用户权限控制

## 快速开始

### 前置要求
- Python (v3.8+)
- pip
- MySQL 或 SQLite

### 安装步骤
1. 进入项目目录：`cd backend-service`
2. 安装依赖：`pip install -r requirements.txt`
3. 设置数据库：`python init_db.py`
4. 启动后端服务器：`python app.py`

## 配置说明

### 数据库配置
在 `App/config.py` 文件中配置数据库连接：

```python
# 数据库配置
USERNAME = 'root'
PASSWORD = 'password'
HOSTNAME = 'localhost'
PORT = '3306'
DATABASE = 'smart_lamp_system'

# 用于JWT签名的密钥
SECRET_KEY = 'your_secret_key_here'
```

### MQTT配置
在 `App/Services/mqtt_service.py` 文件中配置MQTT连接：

```python
# MQTT配置
MQTT_BROKER = 'localhost'
MQTT_PORT = 1883
MQTT_USERNAME = 'admin'
MQTT_PASSWORD = 'password'
```

## API文档

详细的API文档位于 `API_DOCUMENTATION.md` 文件中。

## WebSocket文档

详细的WebSocket API文档位于 `WebSocket_API_Documentation.md` 文件中。

## 开发指南

### 代码规范
- 遵循Python PEP 8规范
- 使用类型提示
- 函数和变量命名使用 snake_case
- 类命名使用 PascalCase

### 调试技巧
- 使用Flask内置的调试模式
- 查看服务器日志
- 使用Postman测试API
- 使用MQTT客户端测试MQTT通信

## 常见问题

### 1. 数据库连接失败
- 检查数据库服务是否运行
- 检查数据库连接配置是否正确
- 检查数据库用户权限

### 2. MQTT连接失败
- 检查MQTT代理服务是否运行
- 检查MQTT连接配置是否正确
- 检查网络连接

### 3. WebSocket连接失败
- 检查WebSocket服务是否运行
- 检查服务器地址配置是否正确
- 检查网络连接

## 贡献指南

欢迎贡献！请随时提交Pull Request。

### 提交规范
- 提交信息清晰明了
- 功能模块分开提交
- 包含必要的测试

## 许可证

本项目采用MIT许可证。
