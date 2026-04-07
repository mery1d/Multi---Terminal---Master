# 首页模块化重构文档

## 项目结构

```
pages/index/
├── index.vue                 # 主页面入口
├── components/              # 可复用组件
│   ├── DeviceStatusCard.vue    # 设备状态卡片
│   ├── BrightnessControlCard.vue # 亮度控制卡片
│   ├── EnvironmentCard.vue       # 环境监测卡片
│   └── SceneModeCard.vue       # 场景模式卡片
├── composables/             # 组合式函数
│   ├── useDeviceState.js       # 设备状态管理
│   ├── useWebSocket.js         # WebSocket连接管理
│   ├── useDeviceControl.js     # 设备控制逻辑
└── config/                  # 配置文件
    └── lightModes.js           # 灯光模式配置
```

## 功能模块说明

### 1. 设备状态管理 (useDeviceState.js)
- 管理所有设备相关状态（在线状态、亮度、模式等）
- 提供设备列表获取和详情获取方法
- 包含状态更新逻辑

### 2. WebSocket连接管理 (useWebSocket.js)
- 处理WebSocket连接生命周期
- 消息路由和分发
- 连接状态监控

### 3. 设备控制逻辑 (useDeviceControl.js)
- 封装所有设备控制API调用
- 提供统一的控制接口
- 错误处理和用户反馈

### 4. 组件化架构
- 每个功能模块独立为组件
- 清晰的props和事件接口
- 支持复用和独立测试

## 使用方式

### 在主页面中使用
```javascript
// 导入组合式函数
import { useDeviceState } from './composables/useDeviceState.js';
import { useWebSocket } from './composables/useWebSocket.js';
import { useDeviceControl } from './composables/useDeviceControl.js';

// 初始化
const deviceState = useDeviceState();
const webSocket = useWebSocket(deviceState);
const deviceControl = useDeviceControl();
```

### 组件使用示例
```vue
<DeviceStatusCard
  :device-name="deviceName"
  :online="online"
  :power-on="powerOn"
  :desk-light="deskLight"
  :scene-mode="getModeLabel"
  :socket-connected="socketConnected"
  @power-change="onPowerChange" />
```

## 数据流

1. **初始化流程**：
   - 获取设备列表 → 获取设备详情 → 初始化WebSocket

2. **状态更新流程**：
   - WebSocket消息 → 组合式函数处理 → 响应式状态更新 → 组件自动更新

3. **控制流程**：
   - 用户操作 → 组件事件 → 组合式函数 → API调用 → 状态同步

## 优势

1. **代码组织清晰**：每个模块职责明确
2. **易于维护**：修改功能只需关注对应模块
3. **可测试性强**：每个模块可独立测试
4. **可复用性高**：组件和组合式函数可在其他页面复用
5. **扩展性好**：新增功能只需添加对应模块

## 注意事项

1. 确保所有依赖项已正确安装
2. 检查API接口路径是否正确
3. 测试WebSocket连接是否正常
4. 验证各组件的props传递是否正确