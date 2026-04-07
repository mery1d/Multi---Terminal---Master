/**
 * 设备状态管理组合式函数
 * 管理设备的核心状态和数据更新
 */

import { ref, computed } from 'vue';
import { getUserDevices, getDeviceDetail } from '@/services/api.js';
import { LIGHT_MODES, getModeInfo } from '../config/lightModes.js';

export function useDeviceState() {
  // 核心响应式状态
  const deviceSn = ref('ESP8266_ECFABCD4FBB2');
  const online = ref(false);
  const powerOn = ref(false);
  const deskLight = ref(50);
  const screenLight = ref(70);
  const sceneMode = ref('normal');
  const temperature = ref(25);
  const humidity = ref(45);
  const lastUpdateTime = ref('--:--');
  const deviceName = ref('智能台灯');
  const isInitialDataLoaded = ref(false);

  // 计算属性
  const getModeLabel = computed(() => {
    return getModeInfo(sceneMode.value)?.label || sceneMode.value;
  });

  /**
   * 更新设备状态
   * @param {Object} data - 设备数据
   */
  const updateDeviceState = (data) => {
    const payload = data.data || {};
    console.log(payload);
    
    // 处理设备离线消息
    if (data.update_type === 'device_offline') {
      // 收到离线通知，直接设置为离线状态
      if (online.value !== false) {
        online.value = false;
        console.log('📵 设备已离线:', payload.device_sn, '原因:', payload.offline_reason || '未知');
      }
      if (payload.last_online) {
        lastUpdateTime.value = formatTime(new Date(payload.last_online));
      }
      return;
    }
    
    // 处理设备上线消息
    if (data.update_type === 'device_online') {
      // 收到上线通知，如果当前不在线则设置为在线
      if (online.value !== true) {
        online.value = true;
        console.log('📶 设备已上线:', payload.device_sn, '状态:', payload.status);
      }
      if (payload.last_seen) {
        lastUpdateTime.value = formatTime(new Date(payload.last_seen));
      }
      return;
    }
    
    // 处理心跳消息
    if (data.update_type === 'heartbeat') {
      // 收到心跳，如果当前不在线则设置为在线
      if (online.value !== true) {
        online.value = true;
        console.log('💓 收到心跳，设备已上线:', payload.device_sn);
      }
      if (payload.ts) {
        lastUpdateTime.value = formatTime(new Date(payload.ts * 1000));
      }
      return;
    }

    // 处理灯状态更新
    if (data.update_type === 'light_state' || payload.type === 'light_state') {
      // 支持多种数据路径：payload.light 或 payload本身
      const lightData = payload.light || payload;
      
      console.log('💡 灯状态数据:', lightData);
      
      if (lightData.Light_state !== undefined) powerOn.value = Boolean(lightData.Light_state);
      if (lightData.isOn !== undefined) powerOn.value = lightData.isOn;
      if (lightData.BrightnessPercent !== undefined) deskLight.value = lightData.BrightnessPercent;
      if (lightData.brightnessPercent !== undefined) deskLight.value = lightData.brightnessPercent;
      if (lightData.brightness !== undefined) deskLight.value = lightData.brightness;
      if (lightData.Mode !== undefined) sceneMode.value = getModeInfo(lightData.Mode)?.name || lightData.Mode;
      if (lightData.mode !== undefined) sceneMode.value = getModeInfo(lightData.mode)?.name || lightData.mode;
      
      if (payload.ts) {
        lastUpdateTime.value = formatTime(new Date(payload.ts * 1000));
      }
      return;
    }

    // 处理传感器数据更新
    if (data.update_type === 'sensor_data' || payload.type === 'sensor_data') {
      const sensorData = payload.sensors || {};
      
      if (sensorData.temp !== undefined) temperature.value = sensorData.temp;
      if (sensorData.humi !== undefined) humidity.value = sensorData.humi;
      
      if (payload.ts) {
        lastUpdateTime.value = formatTime(new Date(payload.ts * 1000));
      }
      return;
    }

    // 处理屏幕状态更新
    if (data.update_type === 'screen_state' || payload.type === 'screen_state') {
      // 支持多种数据路径：payload.screen 或 payload本身
      const screenData = payload.screen || payload;
      
      console.log('🖥️ 屏幕状态数据:', screenData);
      
      if (screenData.brightness !== undefined) screenLight.value = screenData.brightness;
      if (screenData.is_screen_active !== undefined) {
        // 可以根据需要添加屏幕激活状态的处理
        console.log('屏幕激活状态:', screenData.is_screen_active);
      }
      
      if (payload.ts) {
        lastUpdateTime.value = formatTime(new Date(payload.ts * 1000));
      }
      return;
    }

    // 处理状态更新
    if (data.update_type === 'status') {
      if (payload.online !== undefined) online.value = payload.online;
      if (payload.ts) {
        lastUpdateTime.value = formatTime(new Date(payload.ts * 1000));
      }
      return;
    }

    // 通用字段处理
    if (payload.power_on !== undefined) powerOn.value = payload.power_on;
    if (payload.desk_light !== undefined) deskLight.value = payload.desk_light;
    if (payload.screen_light !== undefined) screenLight.value = payload.screen_light;
    if (payload.screen_brightness !== undefined) screenLight.value = payload.screen_brightness;
    if (payload.brightness !== undefined) screenLight.value = payload.brightness;
    if (payload.scene_mode !== undefined) sceneMode.value = payload.scene_mode;
    if (payload.temperature !== undefined) temperature.value = payload.temperature;
    if (payload.humidity !== undefined) humidity.value = payload.humidity;
    if (payload.online !== undefined) online.value = payload.online;
    if (payload.ts) {
      lastUpdateTime.value = formatTime(new Date(payload.ts * 1000));
    }
  };

  /**
   * 获取设备列表
   */
  const fetchDeviceList = async () => {
    try {
      const response = await getUserDevices();
      if (response.success && response.devices?.length > 0) {
        const device = response.devices[0];
        deviceSn.value = device.device_id || device.device_sn;
        deviceName.value = device.device_name || '智能台灯';
        
        // 设置在线状态
        const statusVal = device.status?.online || device.online || device.state || device.is_online;
        online.value = typeof statusVal === 'boolean' 
          ? statusVal 
          : (typeof statusVal === 'string' ? statusVal.toLowerCase() === 'online' : statusVal === 1);
        
        return true;
      }
      return false;
    } catch (error) {
      console.error('获取设备列表失败:', error);
      return false;
    }
  };

  /**
   * 获取设备详情
   */
  const fetchDeviceDetail = async () => {
    if (!deviceSn.value) return false;
    
    try {
      const response = await getDeviceDetail(deviceSn.value);
      if (response.success && response.data) {
        updateDeviceState(response.data);
        return true;
      }
      return false;
    } catch (error) {
      // console.error('获取设备详情失败:', error);
      return false;
    }
  };

  /**
   * 格式化时间
   * @param {Date} date - 日期对象
   * @returns {string} 格式化后的时间
   */
  const formatTime = (date) => {
    const d = new Date(date);
    const hours = d.getHours().toString().padStart(2, '0');
    const minutes = d.getMinutes().toString().padStart(2, '0');
    return `${hours}:${minutes}`;
  };

  return {
    // 状态
    deviceSn,
    online,
    powerOn,
    deskLight,
    screenLight,
    sceneMode,
    temperature,
    humidity,
    lastUpdateTime,
    deviceName,
    isInitialDataLoaded,
    getModeLabel,
    
    // 方法
    updateDeviceState,
    fetchDeviceList,
    fetchDeviceDetail
  };
}