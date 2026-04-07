import { ref } from 'vue';

/**
 * 设备操作组合式函数
 * 管理设备的重启、重置和删除等操作
 */
export const useDeviceActions = () => {
  // 设备操作状态
  const isProcessing = ref(false);
  
  // 重启设备
  const restartDevice = async () => {
    uni.showModal({
      title: '重启设备',
      content: '确定要重启设备吗？',
      success: async (res) => {
        if (res.confirm) {
          isProcessing.value = true;
          uni.showLoading({ title: '重启中...' });
          
          try {
            // 调用后端API: POST /api/device/:id/restart
            // TODO: 替换为实际的API调用
            
            // 实际项目中应该是这样调用API:
            // const response = await request.post(`/api/device/${deviceId}/restart`);
            
            // 模拟重启延迟
            setTimeout(() => {
              isProcessing.value = false;
              uni.hideLoading();
              uni.showToast({
                title: '重启成功',
                icon: 'success'
              });
            }, 2000);
            
          } catch (error) {
            console.error('重启设备失败:', error);
            isProcessing.value = false;
            uni.hideLoading();
            uni.showToast({
              title: '重启失败',
              icon: 'none'
            });
          }
        }
      }
    });
  };
  
  // 恢复出厂设置
  const resetDevice = async () => {
    uni.showModal({
      title: '恢复出厂设置',
      content: '此操作将清除所有设置，确定继续吗？',
      success: async (res) => {
        if (res.confirm) {
          isProcessing.value = true;
          uni.showLoading({ title: '重置中...' });
          
          try {
            // 调用后端API: POST /api/device/:id/reset
            // TODO: 替换为实际的API调用
            
            // 实际项目中应该是这样调用API:
            // const response = await request.post(`/api/device/${deviceId}/reset`);
            
            // 模拟重置延迟
            setTimeout(() => {
              isProcessing.value = false;
              uni.hideLoading();
              uni.showToast({
                title: '重置成功',
                icon: 'success'
              });
            }, 3000);
            
          } catch (error) {
            console.error('恢复出厂设置失败:', error);
            isProcessing.value = false;
            uni.hideLoading();
            uni.showToast({
              title: '重置失败',
              icon: 'none'
            });
          }
        }
      }
    });
  };
  
  // 删除设备
  const deleteDevice = async () => {
    uni.showModal({
      title: '删除设备',
      content: '确定要删除此设备吗？此操作不可恢复。',
      success: async (res) => {
        if (res.confirm) {
          isProcessing.value = true;
          uni.showLoading({ title: '删除中...' });
          
          try {
            // 调用后端API: DELETE /api/device/:id
            // TODO: 替换为实际的API调用
            
            // 实际项目中应该是这样调用API:
            // const response = await request.delete(`/api/device/${deviceId}`);
            
            // 模拟删除延迟
            setTimeout(() => {
              isProcessing.value = false;
              uni.hideLoading();
              uni.showToast({
                title: '删除成功',
                icon: 'success'
              });
              
              // 延迟返回上一页
              setTimeout(() => {
                uni.navigateBack();
              }, 1500);
            }, 2000);
            
          } catch (error) {
            console.error('删除设备失败:', error);
            isProcessing.value = false;
            uni.hideLoading();
            uni.showToast({
              title: '删除失败',
              icon: 'none'
            });
          }
        }
      }
    });
  };
  
  // 切换页面标签
  const switchTab = (tab) => {
    const pages = {
      home: '/pages/index/index',
      device: '/pages/device/control',
      data: '/pages/data/monitor',
      profile: '/pages/profile/profile'
    };
    
    if (pages[tab]) {
      if (tab === 'device' || tab === 'data') {
        uni.navigateTo({
          url: pages[tab]
        });
      } else {
        uni.switchTab({
          url: pages[tab]
        });
      }
    }
  };
  
  return {
    isProcessing,
    restartDevice,
    resetDevice,
    deleteDevice,
    switchTab
  };
};