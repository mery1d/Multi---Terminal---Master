import { ref, onMounted, onUnmounted } from 'vue';
import websocketService from '@/services/websocket-service.js';

// 全局状态引用
let isInitialDataLoaded = null;
let deviceSn = null;
let updateDeviceState = null;

// WebSocket连接状态
const socketConnected = ref(false);

// 是否已初始化WebSocket连接
let isWebSocketInitialized = false;

// 设置全局状态引用
const setupStateReferences = (state) => {
  isInitialDataLoaded = state.isInitialDataLoaded;
  deviceSn = state.deviceSn;
  updateDeviceState = state.updateDeviceState;
  
  // 如果状态引用已设置但WebSocket未初始化，立即初始化
  if (!isWebSocketInitialized && deviceSn) {
    initWebSocket(deviceSn);
  }
};

// 检查是否为目标设备
const isTargetDevice = (message) => {
  // 添加防御性检查，避免undefined错误
  if (!message || typeof message !== 'object') {
    console.warn('⚠️ control.vue 无效的消息对象:', message);
    return false;
  }
  
  // 确保deviceSn已设置
  if (!deviceSn || !deviceSn.value) {
    return false;
  }
  
  // 支持多种设备SN路径：包括直接路径和嵌套路径
  const deviceSN = 
    // 直接在顶层获取
    message.device_sn || 
    // 从嵌套的data中获取
    (message.data && message.data.device_sn) || 
    (message.data && message.data.sn) || 
    // 从嵌套的data.data中获取
    (message.data && message.data.data && message.data.data.device_sn) || 
    (message.data && message.data.data && message.data.data.sn) || 
    // 备用路径
    message.sn;
  
  return deviceSN === deviceSn.value;
};

// 处理WebSocket消息
const handleDeviceUpdate = (data) => {
  // 添加防御性检查，避免undefined错误
  if (!data || typeof data !== 'object') {
    console.warn('⚠️ control.vue 收到无效的消息数据:', data);
    return;
  }
  
  // 确保状态引用已设置
  if (!deviceSn || !updateDeviceState) {
    console.warn('⚠️ control.vue 状态引用未设置，跳过消息处理');
    return;
  }
  
  // 即使isInitialDataLoaded未设置，也要处理消息，避免页面无法响应WebSocket更新
  if (isInitialDataLoaded && !isInitialDataLoaded.value) {
    console.log('⏭️ control.vue API数据未完成加载，但仍处理WebSocket消息');
    // 不返回，继续处理消息
  }

  // 日志记录收到的原始消息
  console.log('📡 control.vue 收到消息:', JSON.stringify(data));

  // 检查是否为目标设备
  if (!isTargetDevice(data)) {
    // 支持多种设备SN路径：包括直接路径和嵌套路径
    const deviceSN = 
      // 直接在顶层获取
      data.device_sn || 
      // 从嵌套的data中获取
      (data.data && data.data.device_sn) || 
      (data.data && data.data.sn) || 
      // 从嵌套的data.data中获取
      (data.data && data.data.data && data.data.data.device_sn) || 
      (data.data && data.data.data && data.data.data.sn) || 
      // 备用路径
      data.sn;
    
    console.log('🔇 control.vue 忽略非目标设备消息:', deviceSN, '当前设备:', deviceSn.value);
    return;
  }

  // 使用全局deviceSn.value作为设备SN
  const deviceSN = deviceSn.value;
  // 标准化消息格式，确保updateDeviceState能正确处理
  let normalizedData = { ...data };
  
  // 首先处理用户提供的示例消息格式：data包含type, d, sn, ts字段
  if (data.data && data.data.d && data.data.sn) {
    normalizedData = {
      device_sn: deviceSN,
      update_type: data.type || data.data.type,
      data: data.data.d,
      ts: data.data.ts || data.timestamp || data.ts || Date.now()
    };
    console.log('🎮 control.vue 处理用户示例消息格式:', normalizedData);
  }
  // 检查是否为嵌套的离线/上线消息格式
  else if (data.data && (data.data.type === 'device_offline' || data.data.type === 'device_online')) {
    normalizedData = {
      device_sn: deviceSN,
      update_type: data.data.type,
      data: data.data.data || data.data,
      ts: data.data.timestamp || data.timestamp || data.ts || Date.now()
    };
  }
  // 处理标准的离线/上线消息格式
  else if (data.type === 'device_offline' || data.type === 'device_online') {
    normalizedData = {
      device_sn: deviceSN,
      update_type: data.type,
      data: data.data,
      ts: data.timestamp || data.ts || Date.now()
    };
  }
  // 如果是其他格式消息 (data包含type, data等字段)
  else if (data.data && data.type) {
    normalizedData = {
      device_sn: deviceSN,
      update_type: data.type,
      data: data.data.d || data.data,
      ts: data.timestamp || data.ts || Date.now()
    };
  }
  // 新格式：嵌套在data中的update_type和data
  else if (data.data && data.data.update_type) {
    normalizedData = {
      device_sn: deviceSN,
      update_type: data.data.update_type,
      data: data.data.data,
      ts: data.data.timestamp || data.timestamp || data.ts || Date.now()
    };
  }
  // 旧格式：直接在data中包含update_type
  else if (data.update_type) {
    normalizedData = {
      device_sn: deviceSN,
      update_type: data.update_type,
      data: data.data,
      ts: data.timestamp || data.ts || Date.now()
    };
  }
  // 防御性默认值
  else {
    normalizedData = {
      device_sn: deviceSN,
      update_type: 'unknown',
      data: data,
      ts: data.timestamp || data.ts || Date.now()
    };
  }

  console.log('✅ control.vue 处理目标设备更新:', normalizedData.update_type, normalizedData);
  updateDeviceState(normalizedData);
};

// 初始化WebSocket连接和监听
const initWebSocket = (deviceSnParam) => {
  console.log('🎮 control.vue 初始化WebSocket连接...');
  
  // 标记为已初始化
  isWebSocketInitialized = true;
  
  // 检查连接状态
  socketConnected.value = websocketService.isConnected();
  console.log('🎮 control.vue 当前WebSocket连接状态:', socketConnected.value ? '已连接' : '未连接');
  
  // 处理传入参数，支持响应式对象或字符串值
  const getDeviceSnValue = () => {
    // 如果有传入参数，优先使用传入参数
    if (deviceSnParam) {
      if (typeof deviceSnParam === 'object' && 'value' in deviceSnParam) {
        return deviceSnParam.value;
      }
      return deviceSnParam;
    }
    // 否则使用全局deviceSn
    return deviceSn ? deviceSn.value : null;
  };
  
  // 注册WebSocket监听
  const registerListeners = () => {
    const snValue = getDeviceSnValue();
    if (snValue) {
      websocketService.subscribeDevice(snValue);
      websocketService.on('user_device_update', (message) => handleDeviceUpdate(message));
      websocketService.on('device_update', (message) => handleDeviceUpdate(message));
      console.log('🎮 control.vue 已注册设备监听，设备SN:', snValue);
    }
  };

  // 如果已连接，直接注册监听
  if (websocketService.isConnected()) {
    registerListeners();
  } else {
    // 否则在认证成功后注册
    websocketService.on('authenticated', registerListeners);
  }

  // 监听连接状态变化
  websocketService.on('connection_status_changed', (status) => {
    // 处理不同格式的status参数
    let isConnected = false;
    if (typeof status === 'boolean') {
      isConnected = status;
    } else if (status && typeof status === 'object') {
      isConnected = status.connected;
    }
    
    socketConnected.value = isConnected;
    console.log('🎮 control.vue WebSocket连接状态变化:', isConnected ? '已连接' : '已断开');
  });
};

// 添加组件挂载时自动初始化
onMounted(() => {
  console.log('🎮 control.vue 组件挂载，检查WebSocket连接状态...');
  
  // 主动检查一次连接状态
  socketConnected.value = websocketService.isConnected();
  console.log('🎮 control.vue 组件挂载时WebSocket连接状态:', socketConnected.value ? '已连接' : '未连接');
  
  // 如果状态引用已设置但WebSocket未初始化，初始化WebSocket
  if (deviceSn && !isWebSocketInitialized) {
    initWebSocket(deviceSn);
  }
});

// 添加组件卸载时清理
onUnmounted(() => {
  console.log('🎮 control.vue 组件卸载，清理WebSocket监听...');
  
  if (deviceSn) {
    cleanupWebSocket(deviceSn.value);
  }
});

// 重连尝试计数器
let reconnectAttempts = 0;
const MAX_RECONNECT_ATTEMPTS = 5;
let reconnectTimer = null;

// 重新连接WebSocket
const reconnectWebSocket = (deviceSnParam) => {
  if (reconnectAttempts >= MAX_RECONNECT_ATTEMPTS) {
    console.error('❌ control.vue 达到最大重连次数，停止重连');
    reconnectAttempts = 0;
    return;
  }
  
  reconnectAttempts++;
  console.log(`🔄 control.vue 尝试重连 (${reconnectAttempts}/${MAX_RECONNECT_ATTEMPTS})...`);
  
  cleanupWebSocket(deviceSnParam);
  initWebSocket(deviceSnParam);
};

// 延迟重连
const scheduleReconnect = (deviceSnParam, delay = 3000) => {
  if (reconnectTimer) {
    clearTimeout(reconnectTimer);
  }
  
  reconnectTimer = setTimeout(() => {
    reconnectWebSocket(deviceSnParam);
  }, delay);
};

// 清理WebSocket监听
const cleanupWebSocket = (deviceSnParam) => {
  console.log('🎮 control.vue 清理WebSocket监听...');
  websocketService.off('user_device_update');
  websocketService.off('device_update');
  websocketService.off('authenticated');
  websocketService.off('connection_status_changed');
  
  // 清除重连计时器
  if (reconnectTimer) {
    clearTimeout(reconnectTimer);
    reconnectTimer = null;
  }
  
  // 处理传入参数，支持响应式对象或字符串值
  const getDeviceSnValue = () => {
    if (deviceSnParam && typeof deviceSnParam === 'object' && 'value' in deviceSnParam) {
      return deviceSnParam.value;
    }
    return deviceSnParam;
  };
  
  // 取消订阅设备
  const snValue = getDeviceSnValue();
  if (snValue) {
    console.log('📱 取消订阅设备:', snValue);
    websocketService.unsubscribeDevice(snValue);
  }
};

// 设备重新订阅
const resubscribeDevice = (newDeviceSn) => {
  console.log('🔄 control.vue 重新订阅设备:', newDeviceSn.value);
  
  // 先清理旧的订阅
  cleanupWebSocket(deviceSn);
  
  // 更新设备SN并重新初始化
  if (deviceSn) {
    deviceSn.value = newDeviceSn.value;
  }
  
  // 重新初始化WebSocket连接
  if (newDeviceSn.value) {
    initWebSocket(newDeviceSn);
  }
};

export function useWebSocket() {
  return {
    socketConnected,
    initWebSocket,
    cleanupWebSocket,
    setupStateReferences,
    resubscribeDevice
  };
}