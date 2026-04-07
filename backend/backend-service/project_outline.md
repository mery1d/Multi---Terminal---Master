# LightLinkStation智能家居控制系统项目大纲

## 一、项目概述
- **项目名称**：LightLinkStation
- **项目类型**：基于Flask的智能家居控制系统
- **主要功能**：设备绑定、远程控制、状态监控、数据上报、历史数据存储与查询
- **技术栈**：
  - **后端框架**：Flask 3.0.0
  - **ORM框架**：Flask-SQLAlchemy 3.1.1, SQLAlchemy 2.0.25
  - **认证授权**：Flask-JWT-Extended 4.6.0, PyJWT 2.8.0
  - **设备通信**：MQTT (paho-mqtt 1.6.1)
  - **数据库迁移**：Flask-Migrate 4.0.5
  - **跨域支持**：Flask-CORS 4.0.0
  - **配置管理**：python-dotenv 1.0.0
  - **HTTP客户端**：requests 2.31.0
  - **前端**：UniApp (Vue.js)

## 二、系统架构

### 1. 后端架构
- **核心框架**：Flask 3.0.0作为主服务框架
- **API实现**：基于Flask-RESTful的RESTful API设计
- **数据访问**：SQLAlchemy 2.0.25负责数据库ORM操作
- **数据库迁移**：Flask-Migrate 4.0.5管理数据库结构变更
- **认证授权**：JWT认证机制（Flask-JWT-Extended 4.6.0）
- **设备通信**：基于MQTT协议的设备通信（paho-mqtt 1.6.1）
- **实时通信**：WebSocket支持（优化版）
- **跨域支持**：Flask-CORS 4.0.0处理跨域请求

### 2. 数据库设计
- **双数据库支持**：MySQL或SQLite（可配置）
- **主要表结构**：users、email_captchas、bind_codes、devices、device_configs、device_data等
- **索引优化**：多字段复合索引、时间索引等性能优化
- **数据存储**：支持JSON格式数据和原始数据备份

### 3. 前端集成
- **支持框架**：UniApp (Vue.js)前端开发
- **响应格式**：统一JSON格式响应
- **认证机制**：基于JWT的前端认证流程

### 4. 通信架构
- **RESTful API**：标准HTTP接口，使用/api前缀统一版本管理
- **WebSocket**：优化版实时通信，支持高性能数据推送
- **MQTT协议**：设备通信标准，主题格式：device/{device_sn}/{功能}/{操作}

### 5. 模块化设计
- **路由模块化**：按功能分类注册（认证、设备、控制、用户、系统）
- **服务层抽象**：核心业务逻辑服务化（Services目录）
- **设备管理抽象**：设备生命周期、状态管理等统一封装（Device目录）
- **中间件支持**：请求处理管道优化

## 三、核心功能模块

### 1. 用户认证与管理
- 用户注册、登录、退出
- 密码修改、账户删除
- JWT令牌管理、刷新
- 邮箱验证码（注册、重置密码）
- 用户资料、偏好设置管理

### 2. 设备管理
- 设备绑定（生成绑定码、检查绑定状态）
- 设备解绑（本地解绑、远程解绑）
- 设备列表、设备详情查询
- 设备信息更新
- 设备状态监控（在线/离线）

### 3. 设备控制
- 灯光控制（开关、亮度、模式、色温）
- 屏幕控制（开关、亮度、自动息屏）
- 批量控制功能
- 设备状态查询

### 4. 数据采集与存储
- 传感器数据采集（温度、湿度）
- 设备运行状态数据存储
- 历史数据查询
- 数据更新接口

### 5. MQTT通信
- 基于MQTT协议的设备通信
- 标准主题格式：device/{device_sn}/{功能}/{操作}
- 设备状态上报与命令下发

## 四、数据模型设计

### 1. 用户表（users）
- 核心字段：id、username、password_hash、email、is_active、created_at、updated_at、last_login_at
- 关联关系：与Device表一对一，与BindCode表一对多

### 2. 邮箱验证码表（email_captchas）
- 核心字段：id、email、code、type、is_used、expires_at、created_at
- 索引优化：idx_email_type、idx_expires_at

### 3. 绑定码表（bind_codes）
- 核心字段：id、user_id、code、status、expires_at、device_mac、device_sn
- 索引优化：idx_code_status、idx_user_status、idx_expires

### 4. 设备表（devices）
- 核心字段：id、device_sn、device_mac、device_name、user_id、status、offline_reason、firmware_version、ip_address
- 状态管理：在线/离线状态跟踪
- 关联关系：与DeviceConfig一对一，与DeviceData一对多

### 5. 设备配置表（device_configs）
- 灯光配置：开关、亮度、模式、色温
- 屏幕配置：开关、亮度、自动息屏时间
- 传感器配置：温度校准、湿度校准
- 最新传感器数据存储
- 约束条件：亮度范围、色温范围等

### 6. 设备数据表（device_data）
- 支持多种数据类型：传感器、灯光、屏幕、心跳、系统数据
- 数据存储：JSON格式和原始数据备份
- 索引优化：idx_device_type_time、idx_device_time

## 五、API接口体系

### 1. 认证接口
- `/api/auth/login` - 用户登录
- `/api/auth/register` - 用户注册
- `/api/auth/logout` - 退出登录
- `/api/auth/captcha` - 获取验证码
- `/api/auth/delete` - 删除账户
- `/api/auth/refresh` - 刷新Token
- `/api/auth/password` - 修改密码

### 2. 设备管理接口
- `/api/devices` - 获取设备列表
- `/api/device` - 基于device_sn参数的设备详情（GET/PUT/DELETE）
- `/api/device/<int:device_id>` - 基于设备ID的设备详情（GET/PUT/DELETE）
- `/api/device/bind` - 生成绑定码
- `/api/device/bind/status` - 检查绑定状态
- `/api/device/unbind` - 设备解绑
- `/api/device/unbind/remote` - 设备远程解绑
- `/api/device/latest` - 获取设备最新数据
- `/api/device/history` - 获取设备历史数据
- `/api/device/all` - 获取设备全量数据

### 3. 控制接口
- `/api/device/light/control` - 灯光控制
- `/api/device/screen/control` - 屏幕控制
- `/api/device/control` - 设备控制
- `/api/control/batch` - 批量控制
- `/api/device/status` - 设备状态查询

### 4. 数据接口
- `/api/device/sensor` - 获取传感器实时数据
- `/api/device/sensor/history` - 获取传感器历史数据
- `/api/device/sensor/update` - 传感器数据更新
- `/api/device/light/update` - 灯光状态更新
- `/api/device/screen/update` - 屏幕状态更新
- `/api/device/all/update` - 全量数据更新
- `/api/realtime/devices` - 获取实时数据
- `/api/realtime/history` - 获取历史数据
- `/api/realtime/statistics` - 获取统计数据
- `/api/realtime/alerts` - 获取告警信息
- `/api/realtime/stream` - 实时流连接

### 5. 用户中心接口
- `/api/user/homepage` - 用户主页
- `/api/user/profile` - 用户资料索引
- `/api/user/stats` - 用户统计
- `/api/user/profile/detail` - 用户详情
- `/api/user/settings` - 用户设置
- `/api/user/me` - 用户资料（GET/PUT）
- `/api/user/preferences` - 用户偏好设置（GET/PUT）
- `/api/user/notifications` - 通知设置（GET/POST）
- `/api/user/notifications/<int:setting_id>` - 通知设置详情（PUT/DELETE）
- `/api/user/dashboard` - 用户仪表板

### 6. 系统接口
- `/api/system/info` - 系统信息（GET）
- `/api/system/config` - 系统配置（GET/PUT）
- `/api/system/logs` - 系统日志（GET/DELETE）
- `/api/system/health` - 健康检查（GET）
- `/api/system/backup` - 备份管理（GET/POST）
- `/api/system/backup/<string:backup_name>` - 备份详情（DELETE）

### 7. 测试接口
- `/api/test` - 测试路由（用于局域网访问测试）
  - **功能**：用于测试WebSocket推送功能和异步执行器性能
  - **方法**：GET
  - **响应**：返回Hello World消息和WebSocket推送状态
  - **特性**：使用高性能异步推送机制，支持立即推送到指定设备
  - **目标设备**：默认推送到设备"ESP8266_ECFABCD4FBB2"

## 六、项目目录结构
### 6.1 项目根目录
```
├── .idea/                             # IDE配置文件
├── API_DOCUMENTATION.md               # API接口文档
├── App/                               # 主应用目录（详细结构见下）
├── Configs/                           # 额外配置目录
├── Docs/                              # 项目文档
│   ├── CODE_FLOW_DOCUMENT.md          # 代码流程文档
│   └── CONTROL_RESPONSE_GUIDE.md      # 控制响应指南
├── README.md                          # 项目说明文档
├── Scripts/                           # 脚本目录
├── Tests/                             # 测试目录
├── WebSocket_API_Documentation.md     # WebSocket API文档
├── WebSocket延迟优化方案.md           # WebSocket性能优化方案
├── app.py                             # 应用入口文件
├── generate_test_token.py             # 测试token生成脚本
├── init_db.py                         # 数据库初始化脚本
├── instance/                          # 实例目录
│   ├── LLS.sql                        # 数据库SQL文件
│   ├── app.db                         # SQLite数据库文件
│   └── lightlink_station.sql          # 数据库SQL文件
├── lightlink.db                       # SQLite数据库文件
├── migrations/                        # 数据库迁移文件
│   ├── add_offline_fields.py          # 离线字段迁移脚本
│   ├── alembic.ini                    # Alembic配置文件
│   ├── env.py                         # 迁移环境脚本
│   └── versions/                      # 迁移版本目录
├── models_to_sql.sql                  # 模型转SQL文件
├── project_outline.md                 # 项目大纲文档
├── requirements.txt                   # 项目依赖文件
└── test_ws_latency_optimized.py       # WebSocket延迟优化测试
```

### 6.2 App主目录结构
```
App/
├── Apis/                       # API接口实现
│   ├── Auth/                   # 认证相关API
│   ├── Control/                # 控制相关API
│   ├── Device/                 # 设备相关API
│   ├── System/                 # 系统相关API
│   ├── Test/                   # 测试API
│   └── User/                   # 用户相关API
├── Config/                     # 配置文件
│   └── device_status_config.py # 设备状态配置
├── Device/                     # 设备管理模块
│   ├── device_lifecycle.py     # 设备生命周期管理
│   ├── device_manager.py       # 设备管理器
│   └── smart_device.py         # 智能设备抽象
├── Extensions/                 # 扩展模块
├── Middleware/                 # 中间件
├── Mqtt/                       # MQTT通信模块
│   ├── hardware_protocol.py    # 硬件通信协议
│   ├── mqtt_ext.py             # MQTT扩展
│   └── user_mqtt_manager.py    # 用户MQTT管理器
├── Services/                   # 核心业务逻辑服务
│   ├── async_executor.py       # 异步执行器
│   ├── device_last_seen_manager.py # 设备最后在线管理
│   ├── device_service.py       # 设备服务
│   ├── device_status_cache.py  # 设备状态缓存
│   ├── device_status_monitor.py # 设备状态监控
│   ├── mqtt_device_service.py  # MQTT设备服务
│   ├── mqtt_service.py         # MQTT服务
│   ├── notification_service.py # 通知服务
│   ├── optimized_websocket_service.py # 优化的WebSocket服务
│   ├── task_service.py         # 任务服务
│   └── user_service.py         # 用户服务
├── Tests/                      # 测试模块
│   └── ws_latency_tester.py    # WebSocket延迟测试
├── Utils/                      # 工具函数和辅助类
│   ├── db_utils.py             # 数据库工具
│   ├── device_status_optimizer.py # 设备状态优化器
│   ├── integration_example.py  # 集成示例
│   ├── logger.py               # 日志工具
│   └── optimized_async_executor.py # 优化的异步执行器
├── static/                     # 静态资源
│   └── websocket_simple_test.html # WebSocket测试页面
├── templates/                  # 模板文件
├── __init__.py                 # 包初始化
├── config.py                   # Flask配置文件
├── exts.py                     # 扩展初始化
├── models.py                   # 数据模型定义
└── urls.py                     # 路由配置文件
```

## 七、部署与开发
### 7.1 环境要求
- **Python版本**：Python 3.7+（推荐Python 3.10+）
- **数据库**：MySQL或SQLite（项目支持两种数据库配置）
- **可选服务**：Redis（用于高级缓存和消息队列）
- **MQTT服务**：支持MQTT协议的消息代理（如Eclipse Mosquitto）

### 7.2 依赖管理
- **依赖文件**：requirements.txt（包含Flask、SQLAlchemy、Flask-Migrate等核心依赖）
- **安装依赖**：`pip install -r requirements.txt`

### 7.3 数据库配置
- **MySQL配置**：在config.py中设置数据库连接信息
- **SQLite配置**：默认使用SQLite，数据存储在项目根目录下的数据库文件中
- **数据库迁移**：使用Flask-Migrate进行数据库迁移（migrations目录）

### 7.4 启动应用
- **开发模式启动**：`python app.py`
- **默认端口**：5000
- **环境变量**：可通过环境变量覆盖配置文件中的设置

### 7.5 开发流程
1. 克隆项目代码
2. 安装依赖
3. 配置数据库连接
4. 运行数据库迁移（如需要）
5. 启动开发服务器
6. 访问API接口进行测试

### 7.6 重要脚本
- **app.py**：应用主入口文件
- **init_db.py**：数据库初始化脚本
- **generate_test_token.py**：测试用Token生成脚本
- **test_ws_latency_optimized.py**：WebSocket延迟优化测试脚本

### 7.7 文档资源
- **README.md**：项目说明文档
- **API_DOCUMENTATION.md**：API接口文档
- **WebSocket_API_Documentation.md**：WebSocket接口文档
- **Docs/CODE_FLOW_DOCUMENT.md**：代码流程文档
- **Docs/CONTROL_RESPONSE_GUIDE.md**：控制响应指南