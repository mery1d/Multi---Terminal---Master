import { ref } from 'vue';

/**
 * 设备设置组合式函数
 * 管理设备的各项设置
 */
export const useDeviceSettings = () => {
  // 设备设置状态
  const autoBrightness = ref(true);
  const nightMode = ref(false);
  
  // 处理自动亮度变化
  const handleAutoBrightnessChange = async (value) => {
    autoBrightness.value = value;
    
    try {
      // 调用后端API: PUT /api/device/:id/settings/auto-brightness
      // TODO: 替换为实际的API调用
      
      // 实际项目中应该是这样调用API:
      // const response = await request.put(`/api/device/${deviceId}/settings/auto-brightness`, {
      //   enabled: value
      // });
      
      // 模拟API调用成功提示
      console.log('自动亮度设置已更新:', value);
      
    } catch (error) {
      console.error('更新自动亮度设置失败:', error);
      // 失败时回滚设置
      autoBrightness.value = !value;
    }
  };
  
  // 处理夜间模式变化
  const handleNightModeChange = async (value) => {
    nightMode.value = value;
    
    try {
      // 调用后端API: PUT /api/device/:id/settings/night-mode
      // TODO: 替换为实际的API调用
      
      // 实际项目中应该是这样调用API:
      // const response = await request.put(`/api/device/${deviceId}/settings/night-mode`, {
      //   enabled: value
      // });
      
      // 模拟API调用成功提示
      console.log('夜间模式设置已更新:', value);
      
    } catch (error) {
      console.error('更新夜间模式设置失败:', error);
      // 失败时回滚设置
      nightMode.value = !value;
    }
  };
  
  // 跳转到定时设置页面
  const goToTimerSettings = () => {
    uni.navigateTo({
      url: '/pages/device/timer'
    });
  };
  
  // 加载设备设置
  const loadDeviceSettings = async () => {
    try {
      // 调用后端API: GET /api/device/:id/settings
      // TODO: 替换为实际的API调用
      
      // 实际项目中应该是这样调用API:
      // const response = await request.get(`/api/device/${deviceId}/settings`);
      // const data = response.data;
      // autoBrightness.value = data.autoBrightness;
      // nightMode.value = data.nightMode;
      
    } catch (error) {
      console.error('加载设备设置失败:', error);
    }
  };
  
  return {
    autoBrightness,
    nightMode,
    handleAutoBrightnessChange,
    handleNightModeChange,
    goToTimerSettings,
    loadDeviceSettings
  };
};