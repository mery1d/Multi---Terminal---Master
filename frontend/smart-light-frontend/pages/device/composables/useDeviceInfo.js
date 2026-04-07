import { ref, onMounted } from 'vue';

/**
 * 设备信息组合式函数
 * 管理设备基本信息的加载、更新和保存
 */
export const useDeviceInfo = () => {
  // 设备基本信息
  const deviceName = ref('客厅主灯');
  const deviceModel = ref('LIGHT-2025');
  const firmwareVersion = ref('v2.1.8');
  const macAddress = ref('A4:C3:F0:85:1B:92');
  const ipAddress = ref('192.168.1.105');
  const online = ref(true);
  const isEditingName = ref(false);
  
  // 加载设备信息
  const loadDeviceInfo = async () => {
    try {
      // 这里可以调用API获取设备信息
      // 调用后端API: GET /api/device/:id/info
      // TODO: 替换为实际的API调用
      
      // 模拟API调用
      uni.showLoading({ title: '加载中...' });
      
      // 实际项目中应该是这样调用API:
      // const response = await request.get(`/api/device/${deviceId}/info`);
      // const data = response.data;
      // deviceName.value = data.name;
      // deviceModel.value = data.model;
      // firmwareVersion.value = data.firmwareVersion;
      // macAddress.value = data.macAddress;
      // ipAddress.value = data.ipAddress;
      // online.value = data.online;
      
      // 模拟数据加载延迟
      setTimeout(() => {
        uni.hideLoading();
      }, 1000);
      
    } catch (error) {
      console.error('加载设备信息失败:', error);
      uni.hideLoading();
      uni.showToast({
        title: '加载失败',
        icon: 'none'
      });
    }
  };
  
  // 切换设备名称编辑状态
  const toggleEditName = async () => {
    if (isEditingName.value) {
      // 如果当前是编辑状态，保存设备名称
      await saveDeviceName();
    }
    isEditingName.value = !isEditingName.value;
  };
  
  // 保存设备名称
  const saveDeviceName = async () => {
    try {
      // 调用后端API: PUT /api/device/:id/name
      // TODO: 替换为实际的API调用
      
      uni.showLoading({ title: '保存中...' });
      
      // 实际项目中应该是这样调用API:
      // const response = await request.put(`/api/device/${deviceId}/name`, {
      //   name: deviceName.value
      // });
      
      // 模拟保存延迟
      setTimeout(() => {
        uni.hideLoading();
        uni.showToast({
          title: '保存成功',
          icon: 'success'
        });
      }, 500);
      
    } catch (error) {
      console.error('保存设备名称失败:', error);
      uni.hideLoading();
      uni.showToast({
        title: '保存失败',
        icon: 'none'
      });
    }
  };
  
  // 组件挂载时加载设备信息
  onMounted(() => {
    loadDeviceInfo();
  });
  
  return {
    deviceName,
    deviceModel,
    firmwareVersion,
    macAddress,
    ipAddress,
    online,
    isEditingName,
    loadDeviceInfo,
    toggleEditName,
    saveDeviceName
  };
};