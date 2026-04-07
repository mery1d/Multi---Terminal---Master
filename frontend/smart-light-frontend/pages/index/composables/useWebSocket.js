/**
 * WebSocket连接管理组合式函数
 * 管理WebSocket连接、订阅和消息处理
 */

import { ref, onMounted, onUnmounted } from 'vue';
import websocketService from '@/services/websocket-service.js';

export function useWebSocket(deviceState) {
  const socketConnected = ref(false);
  let reconnectTimer = null;
  const maxReconnectAttempts = 5;
  const reconnectInterval = 3000; // 3秒
  let reconnectAttempt = 0;
  
  /**
   * 判断是否为当前目标设备 - 支持多种消息格式
   */
  const isTargetDevice = (data) => {
    // 支持多种消息格式：直接路径和嵌套路径
    const deviceSN = 
      // 直接在顶层获取
      data.device_sn || 
      // 从嵌套的data中获取
      (data.data && data.data.device_sn) || 
      (data.data && data.data.sn) || 
      // 从嵌套的data.data中获取（支持用户提供的格式）
      (data.data && data.data.data && data.data.data.device_sn) || 
      (data.data && data.data.data && data.data.data.sn) || 
      // 备用路径
      data.sn || '';
    return data && deviceSN === deviceState.deviceSn.value;
  };

  /**
   * 处理设备更新消息 - 支持新的消息格式
   */
  const handleDeviceUpdate = (data) => {
    console.log('📡 收到设备更新消息:', { data });

    if (!deviceState.isInitialDataLoaded.value) {
      console.log('⏸️ 跳过更新：API数据未加载完成');
      return;
    }

    if (isTargetDevice(data)) {
      // 检查是否为嵌套的离线/上线消息格式（如用户提供的示例）
      const isNestedOfflineOnline = 
        (data.data && (data.data.type === 'device_offline' || data.data.type === 'device_online'));
      
      // 处理嵌套的离线/上线消息格式
      if (isNestedOfflineOnline) {
        const normalizedData = {
          device_sn: data.device_sn || data.data.device_sn || data.data.sn || 
                    (data.data.data && data.data.data.device_sn) || 
                    (data.data.data && data.data.data.sn),
          update_type: data.data.type,
          data: data.data.data || data.data,
          ts: data.data.timestamp || data.timestamp
        };
        console.log('✅ 处理目标设备更新(嵌套离线/上线格式):', normalizedData.update_type, normalizedData);
        deviceState.updateDeviceState(normalizedData);
      }
      // 处理标准的离线/上线消息格式
      else if ((data.type === 'device_offline' || data.type === 'device_online') && data.data) {
        const normalizedData = {
          device_sn: data.device_sn || data.data.device_sn || data.data.sn,
          update_type: data.type,
          data: data.data,
          ts: data.timestamp
        };
        console.log('✅ 处理目标设备更新(标准离线/上线格式):', normalizedData.update_type, normalizedData);
        deviceState.updateDeviceState(normalizedData);
      }
      // 处理其他新格式消息（类型在顶层type字段）
      else if (data.type && data.data && data.data.d) {
        const normalizedData = {
          device_sn: data.data.sn, // 从data.data.sn获取设备SN
          update_type: data.type,
          data: data.data.d, // 提取实际数据内容
          ts: data.timestamp
        };
        console.log('✅ 处理目标设备更新(新格式):', normalizedData.update_type, normalizedData);
        deviceState.updateDeviceState(normalizedData);
      } else {
        // 处理旧格式消息
        console.log('✅ 处理目标设备更新(旧格式):', data.update_type, data);
        deviceState.updateDeviceState(data);
      }
    }
  };

  /**
   * 初始化WebSocket连接和注册监听
   */
  const initWebSocket = () => {
    console.log('📱 首页初始化WebSocket连接和监听...');
    
    // 检查当前连接状态
    socketConnected.value = websocketService.isConnected();
    
    // 如果未连接，尝试重连
    if (!socketConnected.value) {
      reconnectWebSocket();
    }
    
    // 注册事件监听
    const registerListeners = () => {
      if (deviceState.deviceSn.value) {
        websocketService.subscribeDevice(deviceState.deviceSn.value);
        websocketService.on('user_device_update', handleDeviceUpdate);
        websocketService.on('device_update', handleDeviceUpdate);
        // 监听token刷新事件
        websocketService.on('token_refreshed', (data) => {
          console.log('✅ Token已刷新，重新订阅设备:', data.newToken);
          resubscribeDevice();
        });
        console.log('📱 首页已注册设备更新监听，设备SN:', deviceState.deviceSn.value);
      } else {
        console.log('⚠️ deviceSn未初始化，延迟注册事件');
        setTimeout(registerListeners, 1000);
      }
    };

    // 如果已连接，直接注册监听
    if (websocketService.isConnected()) {
      registerListeners();
    } else {
      // 等待认证成功后注册
      websocketService.on('authenticated', registerListeners);
    }

    websocketService.on('subscribed', () => {});
    websocketService.on('connection_status_changed', (status) => {
      socketConnected.value = status.connected;
      console.log(`🔌 WebSocket连接状态变更: ${status.connected ? '已连接' : '已断开'}`);
    });

    websocketService.on('connection_error', (error) => {
      console.error('WebSocket连接错误:', error);
      // 如果发生错误且未达到最大重连次数，尝试重连
      if (reconnectAttempt < maxReconnectAttempts) {
        scheduleReconnect();
      }
    });
  };
  
  /**
   * 尝试重新连接WebSocket
   */
  const reconnectWebSocket = async () => {
    if (reconnectAttempt >= maxReconnectAttempts) {
      console.warn('⚠️ 已达到最大重连次数，停止重连');
      return;
    }
    
    reconnectAttempt++;
    console.log(`🔄 尝试重连WebSocket (${reconnectAttempt}/${maxReconnectAttempts})...`);
    
    try {
      await websocketService.connect();
      console.log('✅ 重连WebSocket成功');
      reconnectAttempt = 0; // 重连成功后重置计数器
      if (deviceState.deviceSn.value) {
        resubscribeDevice(); // 重连成功后重新订阅设备
      }
    } catch (error) {
      console.error(`❌ 重连WebSocket失败 (${reconnectAttempt}/${maxReconnectAttempts}):`, error);
      scheduleReconnect();
    }
  };
  
  /**
   * 安排延迟重连
   */
  const scheduleReconnect = () => {
    if (reconnectTimer) {
      clearTimeout(reconnectTimer);
    }
    
    reconnectTimer = setTimeout(() => {
      reconnectWebSocket();
    }, reconnectInterval);
  };

  /**
   * 清理WebSocket连接 - 只移除监听，不断开连接
   */
  const cleanupWebSocket = () => {
    console.log('📱 首页移除WebSocket监听...');
    websocketService.off('user_device_update', handleDeviceUpdate);
    websocketService.off('device_update', handleDeviceUpdate);
    
    // 清理重连计时器
    if (reconnectTimer) {
      clearTimeout(reconnectTimer);
      reconnectTimer = null;
    }
    
    // 不再断开连接，保持全局连接
    socketConnected.value = websocketService.isConnected();
  };

  /**
   * 重新订阅设备
   */
  const resubscribeDevice = () => {
    if (deviceState.deviceSn.value && socketConnected.value) {
      websocketService.subscribeDevice(deviceState.deviceSn.value);
    }
  };

  return {
    socketConnected,
    initWebSocket,
    cleanupWebSocket,
    resubscribeDevice
  };
}