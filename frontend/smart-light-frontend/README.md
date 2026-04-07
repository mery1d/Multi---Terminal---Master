# 智能灯控制前端

智能灯控制前端是一个基于Vue.js和UniApp开发的跨平台应用，用于控制和监控智能灯设备。

## 项目概述

本项目是智能设备控制系统的前端部分，专门用于控制智能灯设备。它提供了直观的用户界面，使用户能够轻松控制灯光状态、查看设备数据和管理设备设置。

## 功能特性

- **设备控制**：实时控制灯光开关、亮度、颜色等参数
- **设备监控**：实时查看设备状态和运行数据
- **数据可视化**：通过图表展示设备运行统计数据
- **用户认证**：安全的用户登录和权限管理
- **场景模式**：创建和管理不同的灯光场景模式
- **操作日志**：记录设备操作历史
- **实时通信**：基于WebSocket的低延迟数据更新
- **跨平台支持**：支持Web、iOS、Android等平台

## 技术栈

- **Vue.js**：前端框架
- **UniApp**：跨平台应用开发框架
- **WebSocket**：实时通信
- **Chart.js**：数据可视化图表库
- **Vite**：构建工具

## 目录结构

```
smart-light-frontend/
├── pages/             # 页面组件
│   ├── login/         # 登录页面
│   ├── register/      # 注册页面
│   ├── index/         # 首页
│   ├── control/       # 设备控制页面
│   ├── data/          # 数据监测页面
│   ├── management/    # 设备管理页面
│   └── profile/       # 个人中心页面
├── services/          # 服务层
│   ├── api.js         # API服务
│   └── websocket-service.js # WebSocket服务
├── utils/             # 工具函数
│   ├── auth.js        # 认证相关
│   ├── request.js     # HTTP请求
│   └── websocket.js   # WebSocket工具
├── components/        # 通用组件
├── static/            # 静态资源
├── App.vue            # 应用入口
├── main.js            # 主文件
├── pages.json         # 页面配置
├── manifest.json      # 应用配置
└── vite.config.js     # Vite配置
```

## 核心功能模块

### 1. 认证模块
- 用户登录和注册
- JWT token管理
- 权限验证

### 2. 设备控制模块
- 灯光开关控制
- 亮度调节
- 颜色控制
- 场景模式切换

### 3. 数据监测模块
- 实时数据展示
- 历史数据图表
- 统计分析

### 4. 设备管理模块
- 设备添加和删除
- 设备信息查看和编辑
- 设备权限管理

### 5. WebSocket服务
- 实时设备状态更新
- 消息推送
- 连接管理和重连机制

## 快速开始

### 前置要求
- Node.js (v14+)
- npm 或 yarn

### 安装步骤
1. 进入项目目录：`cd smart-light-frontend`
2. 安装依赖：`npm install`
3. 启动开发服务器：`npm run dev`
4. 构建生产版本：`npm run build`

## 配置说明

### 服务器配置
在 `config/server.js` 文件中配置后端服务器地址：

```javascript
// 后端API地址
export const getApiBaseUrl = () => {
  return process.env.NODE_ENV === 'production' 
    ? 'https://api.example.com' 
    : 'http://localhost:5000';
};

// WebSocket服务器地址
export const getWsSecureUrl = () => {
  return process.env.NODE_ENV === 'production' 
    ? 'wss://api.example.com/ws' 
    : 'ws://localhost:5001';
};
```

## 项目结构说明

### 页面结构
- **login.vue**：用户登录页面
- **register.vue**：用户注册页面
- **index.vue**：首页，展示设备状态概览
- **control.vue**：设备控制页面，详细控制设备参数
- **monitor.vue**：数据监测页面，展示设备运行数据
- **manage.vue**：设备管理页面，管理设备列表
- **add.vue**：添加设备页面
- **profile.vue**：个人中心页面

### 服务层
- **api.js**：封装HTTP请求，与后端API通信
- **websocket-service.js**：封装WebSocket通信，实现实时数据更新

### 工具函数
- **auth.js**：处理用户认证和token管理
- **request.js**：封装HTTP请求方法
- **websocket.js**：WebSocket工具函数

## 开发指南

### 代码规范
- 遵循Vue.js代码风格
- 使用ES6+语法
- 组件命名使用 PascalCase
- 变量和函数命名使用 camelCase

### 调试技巧
- 使用浏览器控制台查看日志
- 使用Vue DevTools调试Vue组件
- 使用WebSocket调试工具查看实时通信

## 常见问题

### 1. WebSocket连接失败
- 检查后端WebSocket服务是否运行
- 检查服务器地址配置是否正确
- 检查网络连接

### 2. 设备控制无响应
- 检查设备是否在线
- 检查WebSocket连接状态
- 检查后端服务是否正常

### 3. 数据不更新
- 检查WebSocket连接状态
- 检查设备是否发送数据
- 检查后端数据处理是否正常

## 贡献指南

欢迎贡献！请随时提交Pull Request。

### 提交规范
- 提交信息清晰明了
- 功能模块分开提交
- 包含必要的测试

## 许可证

本项目采用MIT许可证。
