/**
 * 设备控制组合式函数
 * 处理设备控制相关的API调用
 */

import request from '@/utils/request.js';

export function useDeviceControl() {
  /**
   * 控制台灯开关
   * @param {string} deviceSn - 设备序列号
   * @param {boolean} powerOn - 开关状态
   */
  const controlLightPower = async (deviceSn, powerOn) => {
    try {
      const requestData = {
        device_sn: deviceSn,
        power: powerOn ? 1 : 0
      };
      
      console.log('🔌 发送灯控制请求:', requestData);
      
      const response = await request({
        url: '/api/device/light/control',
        method: 'POST',
        data: requestData
      });

      console.log('📡 灯控制响应:', response);

      if (response.success || response.code === 200) {
        console.log('✅ 灯光控制成功:', powerOn ? '开启' : '关闭');
        return { success: true };
      } else {
        console.error('❌ 灯光控制失败:', response.message);
        uni.showToast({ title: response.message || '控制失败', icon: 'none' });
        return { success: false, message: response.message };
      }
    } catch (error) {
      console.error('❌ 灯光控制错误:', error);
      uni.showToast({ title: '控制失败，请检查网络', icon: 'none' });
      return { success: false, message: error.message };
    }
  };

  /**
   * 控制台灯亮度
   * @param {string} deviceSn - 设备序列号
   * @param {number} brightness - 亮度值 (0-100)
   */
  const controlLightBrightness = async (deviceSn, brightness) => {
    try {
      const requestData = {
        device_sn: deviceSn,
        brightness: brightness
      };
      
      console.log('💡 发送亮度调节请求:', requestData);
      
      const response = await request({
        url: '/api/device/light/control',
        method: 'POST',
        data: requestData
      });

      console.log('📡 亮度调节响应:', response);

      if (response.success || response.code === 200) {
        console.log('✅ 亮度调节成功:', brightness + '%');
        return { success: true };
      } else {
        console.error('❌ 亮度调节失败:', response.message);
        uni.showToast({ title: response.message || '调节失败', icon: 'none' });
        return { success: false, message: response.message };
      }
    } catch (error) {
      console.error('❌ 亮度调节错误:', error);
      uni.showToast({ title: '调节失败，请检查网络', icon: 'none' });
      return { success: false, message: error.message };
    }
  };

  /**
   * 控制台灯模式
   * @param {string} deviceSn - 设备序列号
   * @param {string} mode - 模式名称
   */
  const controlLightMode = async (deviceSn, mode) => {
    try {
      const requestData = {
        device_sn: deviceSn,
        mode: mode
      };
      
      console.log('🎨 发送模式切换请求:', requestData);
      
      const response = await request({
        url: '/api/device/light/control',
        method: 'POST',
        data: requestData
      });

      console.log('📡 模式切换响应:', response);

      if (response.success || response.code === 200) {
        console.log('✅ 模式切换成功:', mode);
        return { success: true };
      } else {
        console.error('❌ 模式切换失败:', response.message);
        uni.showToast({ title: response.message || '切换失败', icon: 'none' });
        return { success: false, message: response.message };
      }
    } catch (error) {
      console.error('❌ 模式切换错误:', error);
      uni.showToast({ title: '切换失败，请检查网络', icon: 'none' });
      return { success: false, message: error.message };
    }
  };

  /**
   * 控制屏幕亮度
   * @param {string} deviceSn - 设备序列号
   * @param {number|object} params - 亮度值(0-100)或包含完整参数的对象
   */
  const controlScreenBrightness = async (deviceSn, params) => {
    try {
      let requestData;
      
      // 支持两种调用方式：单个brightness值或完整参数对象
      if (typeof params === 'number') {
        requestData = {
          device_sn: deviceSn,
          brightness: params
        };
      } else {
        requestData = {
          device_sn: deviceSn,
          brightness: params.brightness,
          dim_time_s: params.dim_time_s || 0,
          off_time_s: params.off_time_s || 0
        };
      }
      
      console.log('🖥️ 发送屏幕控制请求:', requestData);
      
      const response = await request({
        url: '/api/device/screen/control',
        method: 'POST',
        data: requestData
      });

      console.log('📡 屏幕控制响应:', response);

      if (response.success || response.code === 200) {
        console.log('✅ 屏幕控制成功:', requestData);
        return { success: true };
      } else {
        console.error('❌ 屏幕控制失败:', response.message);
        uni.showToast({ title: response.message || '控制失败', icon: 'none' });
        return { success: false, message: response.message };
      }
    } catch (error) {
      console.error('❌ 屏幕控制错误:', error);
      uni.showToast({ title: '控制失败，请检查网络', icon: 'none' });
      return { success: false, message: error.message };
    }
  };

  return {
    controlLightPower,
    controlLightBrightness,
    controlLightMode,
    controlScreenBrightness
  };
}