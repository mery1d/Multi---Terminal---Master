import { onLoad, onShow, onHide } from '@dcloudio/uni-app';

// 页面初始化设置
const setupPageInit = ({
  deviceSn,
  fetchDeviceList,
  fetchDeviceDetail,
  initWebSocket,
  cleanupWebSocket
}) => {
  // 页面加载时执行
  onLoad(async () => {
    console.log('📱 页面加载中...');
    
    // 检查路由参数中是否有设备SN
    const route = getCurrentPages()[getCurrentPages().length - 1];
    const snFromParams = route.options.device_sn;
    
    if (snFromParams) {
      console.log('🔍 从路由参数获取设备SN:', snFromParams);
      deviceSn.value = snFromParams;
    }
    
    // 初始化设备列表和WebSocket连接
    await initializePageData();
  });

  // 页面显示时执行
  onShow(async () => {
    console.log('👁️ 页面显示中...');
    
    // 检查路由参数中是否有新的设备SN
    const route = getCurrentPages()[getCurrentPages().length - 1];
    const snFromParams = route.options.device_sn;
    
    if (snFromParams && snFromParams !== deviceSn.value) {
        console.log('🔄 设备SN已变更，重新初始化...', snFromParams);
        deviceSn.value = snFromParams;
        await initializePageData();
    } else if (deviceSn.value) {
      // 如果设备SN存在但列表为空，重新获取设备列表
      fetchDeviceList().catch(err => {
        console.error('❌ 获取设备列表失败:', err);
        uni.showToast({ title: '获取设备列表失败', icon: 'none' });
      });
    }
  });

  // 页面隐藏时执行
  onHide(() => {
    console.log('🙈 页面隐藏中...');
    
    // 清理WebSocket连接，避免后台运行时耗电
    if (deviceSn && deviceSn.value) {
      cleanupWebSocket(deviceSn.value);
    } else {
      console.warn('⚠️ 无法清理WebSocket连接：设备SN不存在');
    }
  });

  // 页面数据初始化
  const initializePageData = async () => {
    try {
      console.log('🚀 开始初始化页面数据...');
      
      // 获取设备列表
      const deviceListResult = await fetchDeviceList();
      if (!deviceListResult) {
        console.warn('⚠️ 设备列表为空');
        uni.showToast({ title: '暂无设备', icon: 'none' });
        return;
      }
      
      // 确保有设备SN后，先初始化WebSocket连接
      if (deviceSn && deviceSn.value) {
        console.log('🎮 开始初始化WebSocket连接...', deviceSn.value);
        initWebSocket(deviceSn.value);
      } else {
        console.warn('⚠️ 无法初始化WebSocket连接：设备SN不存在');
      }
      
      // 获取设备详情
      if (deviceSn.value) {
        const deviceDetailResult = await fetchDeviceDetail();
        if (deviceDetailResult) {
          console.log('✅ 设备详情获取成功');
        } else {
          console.error('❌ 设备详情获取失败');
          uni.showToast({ title: '获取设备详情失败', icon: 'none' });
          
          // 即使设备详情获取失败，也标记API数据已加载，以便WebSocket消息能被处理
          isInitialDataLoaded.value = true;
        }
      }
      
      console.log('✅ 页面数据初始化完成');
    } catch (error) {
      console.error('❌ 页面初始化异常:', error);
      uni.showToast({ title: '页面初始化失败', icon: 'none' });
      
      // 即使发生异常，也标记API数据已加载，以便WebSocket消息能被处理
      if (isInitialDataLoaded) {
        isInitialDataLoaded.value = true;
      }
    }
  };

  // 页面刷新
  const refreshPage = async () => {
    try {
      console.log('🔄 刷新页面数据...');
      
      // 显示加载提示
      uni.showLoading({ title: '刷新中' });
      
      // 清理旧的WebSocket连接
      if (deviceSn && deviceSn.value) {
        cleanupWebSocket(deviceSn.value);
      } else {
        console.warn('⚠️ 无法清理旧WebSocket连接：设备SN不存在');
      }
      
      // 重新初始化页面数据
      await initializePageData();
      
      // 隐藏加载提示
      uni.hideLoading();
      
      console.log('✅ 页面刷新完成');
    } catch (error) {
      console.error('❌ 页面刷新异常:', error);
      uni.hideLoading();
      uni.showToast({ title: '刷新失败', icon: 'none' });
    }
  };

  return {
    initializePageData,
    refreshPage
  };
};

export function usePageSetup() {
  return {
    setupPageInit
  };
}