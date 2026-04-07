import { ref, computed } from 'vue';
import { getModeInfo } from '@/pages/index/config/lightModes.js';
import { getUserDevices, getDeviceDetail } from '@/services/api.js';

// 初始化设备基本状态
const deviceName = ref('智能台灯');
const deviceSn = ref('ESP8266_ECFABCD4FBB2'); // 设置默认设备SN，确保控制功能正常工作
const online = ref(true);
const powerOn = ref(false);
const deskLight = ref(50);
const screenLight = ref(30);
const sceneMode = ref('normal');
const temperature = ref(25);
const humidity = ref(60);
const socketConnected = ref(false);
const isInitialDataLoaded = ref(false);
const lastUpdateTime = ref('--:--');

// 屏幕设置状态
const screenSleepTimeOptions = ['从不', '30秒', '1分钟', '2分钟', '5分钟', '10分钟', '30分钟'];
const screenSleepTimeIndex = ref(2);
const autoDimTimeOptions = ['从不', '30秒', '1分钟', '2分钟', '5分钟', '10分钟', '30分钟'];
const autoDimTimeIndex = ref(1);
const screenAutoBrightness = ref(true);
const screenColorTemp = ref(4000);

// 灯光高级控制状态
const maxRuntimeOptions = ['无限制', '30分钟', '1小时', '2小时', '4小时', '8小时'];
const maxRuntimeIndex = ref(0);
const autoCloseEnabled = ref(true);
const autoCloseTimeOptions = ['5分钟', '10分钟', '30分钟', '1小时', '2小时'];
const autoCloseTimeIndex = ref(1);
const maxBrightnessLimit = ref(100);

// 温湿度传感器控制状态
const environmentMonitoring = ref(true);
const tempLowThreshold = ref(10);
const tempHighThreshold = ref(35);
const humidityLowThreshold = ref(20);
const humidityHighThreshold = ref(80);

// 系统设置状态
const powerSavingMode = ref(false);
const soundEnabled = ref(true);
const indicatorLight = ref(true);

// 折叠状态
const collapsed = ref({
  screen: false,
  light: false,
  environment: false,
  system: false,
  logs: false
});

// 操作日志状态
const operationLogs = ref([]);

// 工具函数 - 时间格式化
const formatTime = (date) => {
  const d = new Date(date);
  const hours = d.getHours().toString().padStart(2, '0');
  const minutes = d.getMinutes().toString().padStart(2, '0');
  return `${hours}:${minutes}`;
};

// 工具函数 - 时间选项转秒数
const convertTimeOptionToSeconds = (timeOption) => {
  switch (timeOption) {
    case '从不':
      return 0;
    case '30秒':
      return 30;
    case '1分钟':
      return 60;
    case '2分钟':
      return 120;
    case '5分钟':
      return 300;
    case '10分钟':
      return 600;
    case '30分钟':
      return 1800;
    default:
      return 0;
  }
};

// 获取场景模式标签
const getSceneModeLabel = (mode) => {
  return getModeInfo(mode)?.label || '普通模式';
};

// 切换折叠状态
const toggleCollapse = (key) => {
  collapsed.value[key] = !collapsed.value[key];
};

// 添加操作日志
const addLog = (action, value = '') => {
  const now = new Date();
  const timeStr = now.toLocaleTimeString('zh-CN', {
    hour12: false,
    hour: '2-digit',
    minute: '2-digit',
    second: '2-digit'
  });
  
  operationLogs.value.unshift({
    time: timeStr,
    action: action,
    value: value
  });
  
  // 限制日志数量，最多保留50条
  if (operationLogs.value.length > 50) {
    operationLogs.value = operationLogs.value.slice(0, 50);
  }
};

// 清空日志
const clearLogs = () => {
  return new Promise((resolve) => {
    uni.showModal({
      title: '提示',
      content: '确定要清空所有操作日志吗？',
      success: (res) => {
        if (res.confirm) {
          operationLogs.value = [];
          uni.showToast({
            title: '日志已清空',
            icon: 'success'
          });
          resolve(true);
        } else {
          resolve(false);
        }
      }
    });
  });
};

// 获取设备列表
const fetchDeviceList = async () => {
  try {
    console.log('🔍 control.vue 获取设备列表...');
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
    console.error('🎮 control.vue 获取设备列表失败:', error);
    return false;
  }
};

// 获取设备详情
const fetchDeviceDetail = async () => {
  if (!deviceSn.value) {
    console.warn('⚠️ control.vue 设备SN未设置，无法获取设备详情');
    return false;
  }
  
  try {
    console.log('🔍 control.vue 获取设备详情...', deviceSn.value);
    const response = await getDeviceDetail(deviceSn.value);
    if (response.success && response.data) {
      console.log('✅ control.vue 设备详情数据:', response.data);
      updateDeviceState(response.data);
      isInitialDataLoaded.value = true; // 标记API数据已加载完成
      return true;
    }
    console.warn('⚠️ control.vue 设备详情获取失败:', response);
    return false;
  } catch (error) {
    console.error('🎮 control.vue 获取设备详情失败:', error);
    return false;
  }
};

// 更新设备状态
const updateDeviceState = (data) => {
  const payload = data.data || data;
  
  console.log('🎮 control.vue 更新设备状态:', data.update_type, payload);
  
  // 处理设备离线消息
  if (data.update_type === 'device_offline') {
    online.value = false;
    if (payload.last_online) {
      lastUpdateTime.value = formatTime(new Date(payload.last_online));
    }
    console.log('📵 设备已离线:', payload.device_sn, '原因:', payload.offline_reason || '未知');
    return;
  }
  
  // 处理设备上线消息
  if (data.update_type === 'device_online') {
    online.value = true;
    if (payload.last_seen) {
      lastUpdateTime.value = formatTime(new Date(payload.last_seen));
    }
    console.log('📶 设备已上线:', payload.device_sn, '状态:', payload.status);
    return;
  }
  
  // 处理心跳消息
  if (data.update_type === 'heartbeat') {
    if (payload.online !== undefined) online.value = payload.online;
    if (payload.ts) {
      lastUpdateTime.value = formatTime(new Date(payload.ts * 1000));
    }
    return;
  }
  
  // 处理灯状态更新 - 支持直接从payload获取数据或从payload.light获取
  if (data.update_type === 'light_state' || payload.type === 'light_state') {
    // 支持payload.light或payload本身作为数据源
    const lightData = payload.light || payload;
    
    // 优先使用isOn字段，这是用户确认的正确同步字段
    const previousPowerState = powerOn.value;
    
    // 支持多种电源状态字段，但isOn具有最高优先级
    if (lightData.isOn !== undefined) {
      powerOn.value = lightData.isOn;
      console.log('💡 根据isOn字段更新开关状态:', lightData.isOn);
    } else if (lightData.Light_state !== undefined) {
      powerOn.value = Boolean(lightData.Light_state);
      console.log('💡 根据Light_state字段更新开关状态:', lightData.Light_state);
    } else if (lightData.isOn1 !== undefined) {
      powerOn.value = lightData.isOn1;
      console.log('💡 根据isOn1字段更新开关状态:', lightData.isOn1);
    }
    
    // 当状态发生变化时记录日志
    if (previousPowerState !== powerOn.value) {
      console.log('💡 开关状态变更:', previousPowerState ? '开启' : '关闭', '→', powerOn.value ? '开启' : '关闭');
    }
    
    // 支持多种亮度字段
    if (lightData.BrightnessPercent !== undefined) deskLight.value = lightData.BrightnessPercent;
    if (lightData.brightnessPercent !== undefined) deskLight.value = lightData.brightnessPercent;
    if (lightData.Light_Brightness !== undefined) deskLight.value = lightData.Light_Brightness;
    if (lightData.brightness !== undefined) deskLight.value = lightData.brightness;
    
    // 处理数字模式值 (1-4) 和字符串模式名称 - 支持所有可能的字段名
    const modeFields = ['mode', 'Mode', 'Light_Mode', 'light_mode', 'scene_mode', 'sceneMode'];
    for (const field of modeFields) {
      if (lightData[field] !== undefined) {
        sceneMode.value = getModeInfo(lightData[field])?.name || lightData[field];
        console.log(`🎮 收到模式更新 (${field}):`, lightData[field], '→', sceneMode.value);
        break; // 只处理第一个找到的有效字段
      }
    }
    
    // 处理时间戳
    if (payload.ts || data.ts) {
      const ts = payload.ts || data.ts;
      lastUpdateTime.value = formatTime(new Date(ts * 1000));
    }
    
    console.log(`💡 灯光状态已更新: 电源=${powerOn.value}, 亮度=${deskLight.value}%, 模式=${sceneMode.value}`);
    return;
  }
  
  // 处理传感器数据更新
  if (data.update_type === 'sensor_data' || payload.type === 'sensor_data') {
    const sensorData = payload.sensor || payload.sensors || payload;
    
    if (sensorData.temp !== undefined) temperature.value = sensorData.temp;
    if (sensorData.Temperature !== undefined) temperature.value = sensorData.Temperature;
    if (sensorData.humi !== undefined) humidity.value = sensorData.humi;
    if (sensorData.Humidity !== undefined) humidity.value = sensorData.Humidity;
    
    if (payload.ts || data.ts) {
      const ts = payload.ts || data.ts;
      lastUpdateTime.value = formatTime(new Date(ts * 1000));
    }
    return;
  }
  
  // 处理屏幕状态更新 - 支持直接从payload获取数据或从payload.screen获取
  if (data.update_type === 'screen_state' || payload.type === 'screen_state') {
    // 支持payload.screen或payload本身作为数据源
    const screenData = payload.screen || payload;
    
    // 支持多种亮度字段
    if (screenData.brightness !== undefined) screenLight.value = screenData.brightness;
    if (screenData.Screen_Brightness !== undefined) screenLight.value = screenData.Screen_Brightness;
    
    // 添加屏幕激活状态处理
    if (screenData.is_screen_active !== undefined) {
      // 这里可以添加屏幕激活状态的处理逻辑
      console.log(`🖥️ 屏幕激活状态: ${screenData.is_screen_active}`);
    }
    
    if (payload.ts || data.ts) {
      const ts = payload.ts || data.ts;
      lastUpdateTime.value = formatTime(new Date(ts * 1000));
    }
    
    console.log(`🖥️ 屏幕状态已更新: 亮度=${screenLight.value}%`);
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
  // 处理所有可能的模式字段 - 支持payload中的各种字段名
  const payloadModeFields = ['mode', 'Mode', 'scene_mode', 'sceneMode', 'light_mode', 'Light_Mode'];
  for (const field of payloadModeFields) {
    if (payload[field] !== undefined) {
      sceneMode.value = getModeInfo(payload[field])?.name || payload[field];
      console.log(`🎮 收到模式更新 (payload.${field}):`, payload[field], '→', sceneMode.value);
      break; // 只处理第一个找到的有效字段
    }
  }
  if (payload.temperature !== undefined) temperature.value = payload.temperature;
  if (payload.humidity !== undefined) humidity.value = payload.humidity;
  if (payload.online !== undefined) online.value = payload.online;
  if (payload.ts) {
    lastUpdateTime.value = formatTime(new Date(payload.ts * 1000));
  }
};

export function useDeviceState() {
  return {
    // 设备基本状态
    deviceName,
    deviceSn,
    online,
    powerOn,
    deskLight,
    screenLight,
    sceneMode,
    temperature,
    humidity,
    socketConnected,
    isInitialDataLoaded,
    lastUpdateTime,
    
    // 屏幕设置状态
    screenSleepTimeOptions,
    screenSleepTimeIndex,
    autoDimTimeOptions,
    autoDimTimeIndex,
    screenAutoBrightness,
    screenColorTemp,
    
    // 灯光高级控制状态
    maxRuntimeOptions,
    maxRuntimeIndex,
    autoCloseEnabled,
    autoCloseTimeOptions,
    autoCloseTimeIndex,
    maxBrightnessLimit,
    
    // 温湿度传感器控制状态
    environmentMonitoring,
    tempLowThreshold,
    tempHighThreshold,
    humidityLowThreshold,
    humidityHighThreshold,
    
    // 系统设置状态
    powerSavingMode,
    soundEnabled,
    indicatorLight,
    
    // 折叠状态
    collapsed,
    
    // 操作日志
    operationLogs,
    
    // 工具函数
    formatTime,
    convertTimeOptionToSeconds,
    getSceneModeLabel,
    
    // 状态操作函数
    toggleCollapse,
    addLog,
    clearLogs,
    fetchDeviceList,
    fetchDeviceDetail,
    updateDeviceState
  };
}