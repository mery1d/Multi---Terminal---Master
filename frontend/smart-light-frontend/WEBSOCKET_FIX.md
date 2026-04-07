# WebSocket连接问题解决方案

## 问题描述
WebSocket连接失败，错误信息：
- `WebSocket connection to 'ws://localhost:5000/socket.io' failed`
- `net::ERR_CONNECTION_REFUSED`

## 根本原因
1. **连接地址错误**：使用了错误的WebSocket端点格式
2. **协议不匹配**：原生WebSocket无法与Socket.IO服务器通信
3. **缺少Socket.IO客户端库**：需要专门的Socket.IO客户端

## 解决方案

### 1. 正确的连接方式
```javascript
// ❌ 错误方式
const socket = new WebSocket('ws://localhost:5000/socket.io');

// ✅ 正确方式
const socket = io('http://localhost:5000');
```

### 2. 使用Socket.IO客户端
- 引入Socket.IO客户端库：
```html
<!-- 本地版本 -->
<script src="./socket.io.min.js"></script>

<!-- CDN版本（备用） -->
<script src="https://cdn.jsdelivr.net/npm/socket.io-client@4.7.2/dist/socket.io.min.js"></script>
```

### 3. 事件处理更新
```javascript
// 原生WebSocket事件 -> Socket.IO事件
socket.onopen = () => {}     →  socket.on('connect', () => {})
socket.onmessage = () => {}  →  socket.on('event_name', () => {})
socket.onclose = () => {}    →  socket.on('disconnect', () => {})
socket.onerror = () => {}    →  socket.on('connect_error', () => {})

// 发送消息
socket.send(data)            →  socket.emit('event_name', data)
```

### 4. 认证方式更新
```javascript
// 连接时携带token
const socket = io('http://localhost:5000', {
  auth: { token: 'your_jwt_token' },
  transports: ['websocket', 'polling']
});

// 或连接后认证
socket.emit('authenticate', { token: 'your_jwt_token' });
```

### 5. 设备订阅方式
```javascript
// 订阅单个设备
socket.emit('subscribe_device', 'ESP8266_ECFABCD4FBB2');

// 订阅用户所有设备
socket.emit('subscribe_user_devices');
```

## 提供的测试工具

### 1. Web版本测试页面
- `static/websocket-test-socketio.html` - 完整的Socket.IO测试页面
- `static/test-connection.html` - 简单连接测试

### 2. uni-app版本测试页面
- `pages/websocket-test-socketio/websocket-test-socketio.vue` - uni-app Socket.IO测试
- `utils/socket.io.js` - uni-app兼容的Socket.IO客户端

## 使用说明

### Web版本
1. 启动HTTP服务器：
   ```bash
   python -m http.server 8080
   ```
2. 访问测试页面：
   ```
   http://localhost:8080/static/websocket-test-socketio.html
   ```

### uni-app版本
1. 确保后端服务器运行在 `http://localhost:5000`
2. 在HBuilderX中运行项目
3. 导航到"Socket.IO测试"页面

## 验证步骤

1. **后端服务检查**：
   ```bash
   # 检查5000端口
   netstat -ano | findstr :5000
   
   # 测试API
   curl -X POST http://localhost:5000/api/auth/login -H "Content-Type: application/json" -d '{"email":"306859079@qq.com","password":"123456"}'
   ```

2. **WebSocket连接测试**：
   - 打开测试页面
   - 使用邮箱登录获取token
   - 点击"连接Socket.IO"
   - 验证连接状态显示"已连接"

3. **功能测试**：
   - 测试认证功能
   - 测试设备订阅
   - 运行快速测试流程

## 常见问题

### Q: 连接仍然失败？
A: 检查以下几点：
- 后端服务是否启动（5000端口监听）
- 防火墙是否阻止连接
- 浏览器控制台查看具体错误

### Q: 认证失败？
A: 确保：
- token有效且未过期
- 使用正确的认证事件名
- 后端认证逻辑正常

### Q: 设备订阅无响应？
A: 检查：
- 设备SN是否正确
- 用户是否有权限访问该设备
- 后端设备订阅逻辑

## 技术栈
- **前端**：Socket.IO-client v4.7.2
- **后端**：Python Flask-SocketIO
- **协议**：WebSocket + Socket.IO协议
- **认证**：JWT Token

## 联系支持
如有问题，请检查浏览器控制台日志或联系开发团队。