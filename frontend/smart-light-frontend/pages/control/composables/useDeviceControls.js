import { useDeviceControl } from '@/pages/index/composables/useDeviceControl.js';

// 创建设备控制实例 - 直接复用index页面的控制功能
const deviceControl = useDeviceControl();

// 处理电源开关控制 - 完全复用index页面的控制功能
const handlePowerChange = async (e, deviceSn, powerOn, addLog) => {
  // 确保deviceSn始终有效
  const sn = typeof deviceSn === 'string' ? deviceSn : (deviceSn.value );
  const newPowerState = e.detail.value;
  
  console.log('🔌 发送灯控制请求:', { device_sn: sn, power: newPowerState ? 1 : 0 });
  
  const result = await deviceControl.controlLightPower(sn, newPowerState);
  if (result.success) {
    // 兼容powerOn是ref对象或普通布尔值的情况
    if (powerOn && typeof powerOn === 'object' && 'value' in powerOn) {
      powerOn.value = newPowerState;
    }
    console.log('✅ 灯光控制成功:', newPowerState ? '开启' : '关闭');
    addLog('灯光控制', newPowerState ? '开启' : '关闭');
  }
};

// 处理台灯亮度调节 - 完全复用index页面的控制功能
const handleDeskLightChange = async (e, deviceSn, deskLight, addLog) => {
  // 确保deviceSn始终有效
  const sn = typeof deviceSn === 'string' ? deviceSn : (deviceSn.value);
  const newBrightness = e.detail.value;
  
  console.log('💡 发送亮度调节请求:', { device_sn: sn, brightness: newBrightness });
  
  const result = await deviceControl.controlLightBrightness(sn, newBrightness);
  if (result.success) {
    // 兼容deskLight是ref对象或普通数值的情况
    if (deskLight && typeof deskLight === 'object' && 'value' in deskLight) {
      deskLight.value = newBrightness;
    }
    console.log('✅ 亮度调节成功:', newBrightness + '%');
    addLog('亮度调节', newBrightness + '%');
  }
};

// 处理屏幕亮度调节 - 完全复用index页面的控制功能
const handleScreenLightChange = async (e, deviceSn, screenLight, autoDimTimeOptions, autoDimTimeIndex, screenSleepTimeOptions, screenSleepTimeIndex, convertTimeOptionToSeconds, addLog) => {
  // 确保deviceSn始终有效
  const sn = typeof deviceSn === 'string' ? deviceSn : (deviceSn.value);
  
  const newBrightness = e.detail.value;
  // 兼容autoDimTimeIndex和screenSleepTimeIndex可能不是ref对象的情况
  const autoDimIndex = autoDimTimeIndex && typeof autoDimTimeIndex === 'object' && 'value' in autoDimTimeIndex ? autoDimTimeIndex.value : autoDimTimeIndex;
  const screenSleepIndex = screenSleepTimeIndex && typeof screenSleepTimeIndex === 'object' && 'value' in screenSleepTimeIndex ? screenSleepTimeIndex.value : screenSleepTimeIndex;
  
  const dimTimeSeconds = convertTimeOptionToSeconds(autoDimTimeOptions[autoDimIndex]);
  const offTimeSeconds = convertTimeOptionToSeconds(screenSleepTimeOptions[screenSleepIndex]);
  
  console.log('🖥️ 发送屏幕亮度调节请求:', { 
    device_sn: sn, 
    brightness: newBrightness,
    dim_time_s: dimTimeSeconds,
    off_time_s: offTimeSeconds
  });
  
  const result = await deviceControl.controlScreenBrightness(sn, {
    brightness: newBrightness,
    dim_time_s: dimTimeSeconds,
    off_time_s: offTimeSeconds
  });
  if (result.success) {
    // 兼容screenLight是ref对象或普通数值的情况
    if (screenLight && typeof screenLight === 'object' && 'value' in screenLight) {
      screenLight.value = newBrightness;
    }
    console.log('✅ 屏幕亮度调节成功:', newBrightness + '%');
    addLog('屏幕亮度调节', newBrightness + '%');
  }
};

// 处理模式切换 - 完全复用index页面的控制功能
const handleModeChange = async (newMode, deviceSn, online, powerOn, sceneMode, getSceneModeLabel, addLog) => {
  // 确保deviceSn始终有效
  const sn = typeof deviceSn === 'string' ? deviceSn : (deviceSn.value );
  
  // 兼容online和powerOn可能不是ref对象的情况
  const onlineStatus = online && typeof online === 'object' && 'value' in online ? online.value : online;
  const powerStatus = powerOn && typeof powerOn === 'object' && 'value' in powerOn ? powerOn.value : powerOn;
  
  if (!onlineStatus || !powerStatus) return;
  
  // 保存当前开关状态，用于模式切换后验证
  const currentPowerState = powerStatus;
  console.log('🎨 发送模式切换请求:', { device_sn: sn, mode: newMode });
  
  const result = await deviceControl.controlLightMode(sn, newMode);
  if (result.success) {
    // 兼容sceneMode是ref对象的情况
    if (sceneMode && typeof sceneMode === 'object' && 'value' in sceneMode) {
      sceneMode.value = newMode;
    }
    console.log('✅ 模式切换成功:', newMode);
    addLog('模式切换', getSceneModeLabel(newMode));
    
    // 确保模式切换后开关状态保持一致
    if (powerStatus !== currentPowerState) {
      console.log('⚠️ 模式切换后开关状态不一致，修正为:', currentPowerState);
      powerOn.value = currentPowerState;
    }
  }
};

// 处理屏幕休眠时间设置 - 完全复用index页面的控制功能
const handleScreenSleepTimeChange = async (e, deviceSn, screenSleepTimeIndex, screenSleepTimeOptions, autoDimTimeOptions, autoDimTimeIndex, screenLight, convertTimeOptionToSeconds, addLog) => {
  // 兼容screenSleepTimeIndex可能不是ref对象的情况
  if (screenSleepTimeIndex && typeof screenSleepTimeIndex === 'object' && 'value' in screenSleepTimeIndex) {
    screenSleepTimeIndex.value = e.detail.value;
  }
  
  // 确保deviceSn始终有效
  const sn = typeof deviceSn === 'string' ? deviceSn : (deviceSn.value );
  
  try {
    // 兼容screenSleepTimeIndex和autoDimTimeIndex可能不是ref对象的情况
    const screenSleepIndex = screenSleepTimeIndex && typeof screenSleepTimeIndex === 'object' && 'value' in screenSleepTimeIndex ? screenSleepTimeIndex.value : screenSleepTimeIndex;
    const autoDimIndex = autoDimTimeIndex && typeof autoDimTimeIndex === 'object' && 'value' in autoDimTimeIndex ? autoDimTimeIndex.value : autoDimTimeIndex;
    
    const offTimeSeconds = convertTimeOptionToSeconds(screenSleepTimeOptions[screenSleepIndex]);
    const dimTimeSeconds = convertTimeOptionToSeconds(autoDimTimeOptions[autoDimIndex]);
    
    // 兼容screenLight可能不是ref对象的情况
    const currentScreenLight = screenLight && typeof screenLight === 'object' && 'value' in screenLight ? screenLight.value : screenLight;
    
    console.log('🖥️ 设置屏幕休眠时间:', screenSleepTimeOptions[screenSleepIndex], `(${offTimeSeconds}秒)`);
    
    const response = await deviceControl.controlScreenBrightness(sn, {
      brightness: currentScreenLight,
      dim_time_s: dimTimeSeconds,
      off_time_s: offTimeSeconds
    });
    
    if (response.success) {
      console.log('✅ 屏幕休眠时间设置成功');
      uni.showToast({ title: '设置成功', icon: 'success' });
      addLog('屏幕休眠时间设置', screenSleepTimeOptions[screenSleepTimeIndex.value]);
    } else {
      console.error('❌ 屏幕休眠时间设置失败:', response.message);
      uni.showToast({ title: response.message || '设置失败', icon: 'none' });
    }
  } catch (error) {
    console.error('❌ 屏幕休眠时间设置异常:', error);
    uni.showToast({ title: '设置失败', icon: 'none' });
  }
};

// 处理自动调光时间设置 - 完全复用index页面的控制功能
const handleAutoDimTimeChange = async (e, deviceSn, autoDimTimeIndex, autoDimTimeOptions, screenSleepTimeOptions, screenSleepTimeIndex, screenLight, convertTimeOptionToSeconds, addLog) => {
  // 兼容autoDimTimeIndex可能不是ref对象的情况
  if (autoDimTimeIndex && typeof autoDimTimeIndex === 'object' && 'value' in autoDimTimeIndex) {
    autoDimTimeIndex.value = e.detail.value;
  }
  
  // 确保deviceSn始终有效
  const sn = typeof deviceSn === 'string' ? deviceSn : (deviceSn.value );
  
  try {
    // 兼容autoDimTimeIndex和screenSleepTimeIndex可能不是ref对象的情况
    const autoDimIndex = autoDimTimeIndex && typeof autoDimTimeIndex === 'object' && 'value' in autoDimTimeIndex ? autoDimTimeIndex.value : autoDimTimeIndex;
    const screenSleepIndex = screenSleepTimeIndex && typeof screenSleepTimeIndex === 'object' && 'value' in screenSleepTimeIndex ? screenSleepTimeIndex.value : screenSleepTimeIndex;
    
    const dimTimeSeconds = convertTimeOptionToSeconds(autoDimTimeOptions[autoDimIndex]);
    const offTimeSeconds = convertTimeOptionToSeconds(screenSleepTimeOptions[screenSleepIndex]);
    
    // 兼容screenLight可能不是ref对象的情况
    const currentScreenLight = screenLight && typeof screenLight === 'object' && 'value' in screenLight ? screenLight.value : screenLight;
    
    console.log('🖥️ 设置自动调光时间:', autoDimTimeOptions[autoDimIndex], `(${dimTimeSeconds}秒)`);
    
    const response = await deviceControl.controlScreenBrightness(sn, {
      brightness: currentScreenLight,
      dim_time_s: dimTimeSeconds,
      off_time_s: offTimeSeconds
    });
    
    if (response.success) {
      console.log('✅ 自动调光时间设置成功');
      uni.showToast({ title: '设置成功', icon: 'success' });
      addLog('自动调光时间设置', autoDimTimeOptions[autoDimTimeIndex.value]);
    } else {
      console.error('❌ 自动调光时间设置失败:', response.message);
      uni.showToast({ title: response.message || '设置失败', icon: 'none' });
    }
  } catch (error) {
    console.error('❌ 自动调光时间设置异常:', error);
    uni.showToast({ title: '设置失败', icon: 'none' });
  }
};

// 处理屏幕自动亮度设置
const handleScreenAutoBrightnessChange = (e, screenAutoBrightness, addLog) => {
  // 兼容screenAutoBrightness可能不是ref对象的情况
  if (screenAutoBrightness && typeof screenAutoBrightness === 'object' && 'value' in screenAutoBrightness) {
    screenAutoBrightness.value = e.detail.value;
    addLog('屏幕自动亮度', screenAutoBrightness.value ? '开启' : '关闭');
    console.log('屏幕自动亮度:', screenAutoBrightness.value);
  }
};

// 处理屏幕色温调节
const handleScreenColorTempChange = (e, screenColorTemp, addLog) => {
  // 兼容screenColorTemp可能不是ref对象的情况
  if (screenColorTemp && typeof screenColorTemp === 'object' && 'value' in screenColorTemp) {
    screenColorTemp.value = e.detail.value;
    addLog('屏幕色温调节', screenColorTemp.value + 'K');
    console.log('屏幕色温:', screenColorTemp.value);
  }
};

// 处理最大运行时间设置
const handleMaxRuntimeChange = (e, maxRuntimeIndex, maxRuntimeOptions, addLog) => {
  // 兼容maxRuntimeIndex可能不是ref对象的情况
  if (maxRuntimeIndex && typeof maxRuntimeIndex === 'object' && 'value' in maxRuntimeIndex) {
    maxRuntimeIndex.value = e.detail.value;
    addLog('最大运行时间设置', maxRuntimeOptions[maxRuntimeIndex.value]);
    console.log('最大运行时间:', maxRuntimeOptions[maxRuntimeIndex.value]);
  }
};

// 处理无操作自动关闭开关
const handleAutoCloseToggle = (e, autoCloseEnabled, addLog) => {
  // 兼容autoCloseEnabled可能不是ref对象的情况
  if (autoCloseEnabled && typeof autoCloseEnabled === 'object' && 'value' in autoCloseEnabled) {
    autoCloseEnabled.value = e.detail.value;
    addLog('无操作自动关闭', autoCloseEnabled.value ? '开启' : '关闭');
    console.log('无操作自动关闭:', autoCloseEnabled.value);
  }
};

// 处理无操作关闭时间设置
const handleAutoCloseTimeChange = (e, autoCloseTimeIndex, autoCloseTimeOptions, addLog) => {
  // 兼容autoCloseTimeIndex可能不是ref对象的情况
  if (autoCloseTimeIndex && typeof autoCloseTimeIndex === 'object' && 'value' in autoCloseTimeIndex) {
    autoCloseTimeIndex.value = e.detail.value;
    addLog('无操作关闭时间设置', autoCloseTimeOptions[autoCloseTimeIndex.value]);
    console.log('无操作关闭时间:', autoCloseTimeOptions[autoCloseTimeIndex.value]);
  }
};

// 处理最大亮度限制设置
const handleMaxBrightnessChange = (e, maxBrightnessLimit, addLog) => {
  // 兼容maxBrightnessLimit可能不是ref对象的情况
  if (maxBrightnessLimit && typeof maxBrightnessLimit === 'object' && 'value' in maxBrightnessLimit) {
    maxBrightnessLimit.value = e.detail.value;
    addLog('最大亮度限制设置', maxBrightnessLimit.value + '%');
    console.log('最大亮度限制:', maxBrightnessLimit.value);
  }
};

// 处理环境监测开关
const handleEnvironmentMonitoringChange = (e, environmentMonitoring, addLog) => {
  // 兼容environmentMonitoring可能不是ref对象的情况
  if (environmentMonitoring && typeof environmentMonitoring === 'object' && 'value' in environmentMonitoring) {
    environmentMonitoring.value = e.detail.value;
    addLog('环境监测', environmentMonitoring.value ? '开启' : '关闭');
    console.log('环境监测:', environmentMonitoring.value);
  }
};

// 处理低温报警阈值设置
const handleTempLowThresholdChange = (e, tempLowThreshold, addLog) => {
  // 兼容tempLowThreshold可能不是ref对象的情况
  if (tempLowThreshold && typeof tempLowThreshold === 'object' && 'value' in tempLowThreshold) {
    tempLowThreshold.value = e.detail.value;
    addLog('低温报警阈值设置', tempLowThreshold.value + '°C');
    console.log('低温报警阈值:', tempLowThreshold.value);
  }
};

// 处理高温报警阈值设置
const handleTempHighThresholdChange = (e, tempHighThreshold, addLog) => {
  // 兼容tempHighThreshold可能不是ref对象的情况
  if (tempHighThreshold && typeof tempHighThreshold === 'object' && 'value' in tempHighThreshold) {
    tempHighThreshold.value = e.detail.value;
    addLog('高温报警阈值设置', tempHighThreshold.value + '°C');
    console.log('高温报警阈值:', tempHighThreshold.value);
  }
};

// 处理低湿报警阈值设置
const handleHumidityLowThresholdChange = (e, humidityLowThreshold, addLog) => {
  // 兼容humidityLowThreshold可能不是ref对象的情况
  if (humidityLowThreshold && typeof humidityLowThreshold === 'object' && 'value' in humidityLowThreshold) {
    humidityLowThreshold.value = e.detail.value;
    addLog('低湿报警阈值设置', humidityLowThreshold.value + '%');
    console.log('低湿报警阈值:', humidityLowThreshold.value);
  }
};

// 处理高湿报警阈值设置
const handleHumidityHighThresholdChange = (e, humidityHighThreshold, addLog) => {
  // 兼容humidityHighThreshold可能不是ref对象的情况
  if (humidityHighThreshold && typeof humidityHighThreshold === 'object' && 'value' in humidityHighThreshold) {
    humidityHighThreshold.value = e.detail.value;
    addLog('高湿报警阈值设置', humidityHighThreshold.value + '%');
    console.log('高湿报警阈值:', humidityHighThreshold.value);
  }
};

// 处理节能模式开关
const handlePowerSavingModeChange = (e, powerSavingMode, addLog) => {
  // 兼容powerSavingMode可能不是ref对象的情况
  if (powerSavingMode && typeof powerSavingMode === 'object' && 'value' in powerSavingMode) {
    powerSavingMode.value = e.detail.value;
    addLog('节能模式', powerSavingMode.value ? '开启' : '关闭');
    console.log('节能模式:', powerSavingMode.value);
  }
};

// 处理声音提示开关
const handleSoundToggle = (e, soundEnabled, addLog) => {
  // 兼容soundEnabled可能不是ref对象的情况
  if (soundEnabled && typeof soundEnabled === 'object' && 'value' in soundEnabled) {
    soundEnabled.value = e.detail.value;
    addLog('声音提示', soundEnabled.value ? '开启' : '关闭');
    console.log('声音提示:', soundEnabled.value);
  }
};

// 处理指示灯开关
const handleIndicatorLightToggle = (e, indicatorLight, addLog) => {
  // 兼容indicatorLight可能不是ref对象的情况
  if (indicatorLight && typeof indicatorLight === 'object' && 'value' in indicatorLight) {
    indicatorLight.value = e.detail.value;
    addLog('指示灯', indicatorLight.value ? '开启' : '关闭');
    console.log('指示灯:', indicatorLight.value);
  }
};

export function useDeviceControls() {
  return {
    // 设备控制实例
    deviceControl,
    
    // 设备控制处理函数
    handlePowerChange,
    handleDeskLightChange,
    handleScreenLightChange,
    handleModeChange,
    handleScreenSleepTimeChange,
    handleAutoDimTimeChange,
    handleScreenAutoBrightnessChange,
    handleScreenColorTempChange,
    handleMaxRuntimeChange,
    handleAutoCloseToggle,
    handleAutoCloseTimeChange,
    handleMaxBrightnessChange,
    handleEnvironmentMonitoringChange,
    handleTempLowThresholdChange,
    handleTempHighThresholdChange,
    handleHumidityLowThresholdChange,
    handleHumidityHighThresholdChange,
    handlePowerSavingModeChange,
    handleSoundToggle,
    handleIndicatorLightToggle
  };
}