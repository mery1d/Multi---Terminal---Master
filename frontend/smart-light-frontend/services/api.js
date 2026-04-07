// 用户设备相关API
import request from '@/utils/request.js';

// 获取用户设备列表
export async function getUserDevices() {
  try {
    console.log('正在调用 /api/devices 接口...');
    const response = await request({
      url: '/api/devices',
      method: 'GET'
    });
    
    console.log('设备列表响应:', response);
    
    if (response.code === 200) {
      return {
        success: true,
        devices: response.data.devices || [],
        total: response.data.total || 0
      };
    } else {
      return {
        success: false,
        message: response.message || '获取设备列表失败',
        devices: []
      };
    }
  } catch (error) {
    console.error('获取设备列表失败:', error);
    return {
      success: false,
      message: '网络连接失败',
      devices: []
    };
  }
}

// 获取设备详情
export async function getDeviceDetail(deviceSn) {
  try {
    const requestData = { device_sn: deviceSn };
    console.log('正在调用 /api/device 接口，请求数据:', requestData);
    const response = await request({
      url: '/api/device',
      method: 'POST',
      data: requestData
    });
    
    console.log('设备详情响应:', response);
    
    if (response.code === 200) {
      return {
        success: true,
        data: response.data,
        message: response.message || '获取成功'
      };
    } else {
      return {
        success: false,
        message: response.message || '获取设备详情失败',
        data: null
      };
    }
  } catch (error) {
    console.error('获取设备详情失败:', error);
    return {
      success: false,
      message: '网络连接失败',
      data: null
    };
  }
}

// 检查用户是否已绑定设备
export async function checkUserHasDevices() {
  const result = await getUserDevices();
  return {
    hasDevices: result.success && result.devices.length > 0,
    firstDevice: result.success && result.devices.length > 0 ? result.devices[0] : null,
    ...result
  };
}