# HBuilderX 启动指南

## 🚀 在HBuilderX中启动项目

### 方法1：使用HBuilderX内置运行
1. **打开HBuilderX**
2. **文件 → 打开目录** 选择 `e:\Code_all\Trea\App\LightLinkStation`
3. **运行 → 运行到浏览器 → H5**

### 方法2：使用命令行（推荐）
1. **以管理员身份**打开命令提示符
2. **切换到项目目录**:
   ```bash
   cd e:\Code_all\Trea\App\LightLinkStation
   ```
3. **安装依赖**:
   ```bash
   npm install --registry=https://registry.npmmirror.com
   ```
4. **启动开发服务器**:
   ```bash
   npm run dev:h5
   ```

### 方法3：双击启动
直接双击运行 `start-dev.bat` 文件

## 🔧 常见问题解决

### 1. 权限错误（EPERM）
- **原因**: Node.js缓存目录权限不足
- **解决**: 
  1. 以管理员身份运行命令提示符
  2. 执行：
  ```bash
  npm cache clean --force
  npm config set cache C:\Users\%USERNAME%\.npm-cache
  ```

### 2. 依赖安装失败
- **原因**: 网络问题或版本冲突
- **解决**:
  ```bash
  npm install --legacy-peer-deps
  ```

### 3. uni-app CLI未找到
- **原因**: 全局CLI未安装
- **解决**:
  ```bash
  npm install -g @dcloudio/uni-cli
  ```

## 📱 测试页面访问

启动成功后，你可以访问以下测试页面：

1. **Socket.IO测试**: http://localhost:3000/#/pages/websocket-test-socketio/websocket-test-socketio
2. **WebSocket测试**: http://localhost:3000/#/pages/websocket-test/websocket-test
3. **API测试**: http://localhost:3000/#/pages/test/test

## 🎯 验证步骤

1. **检查启动日志** - 确保没有红色错误
2. **访问测试页面** - 查看Socket.IO连接状态
3. **检查网络请求** - F12开发者工具查看WebSocket连接
4. **测试认证功能** - 使用测试账号登录

## 📞 技术支持

如果仍有问题，请检查：
- Node.js版本（建议16.x或18.x）
- npm版本（建议8.x以上）
- HBuilderX版本（建议最新版）
- 防火墙/杀毒软件设置