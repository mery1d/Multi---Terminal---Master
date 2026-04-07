import { onMounted, onUnmounted } from 'vue';

/**
 * 数据页面操作逻辑组合式函数
 */
export const useDataOperations = (dataState) => {
  
  /**
   * 初始化图表
   */
  const initChart = () => {
    try {
      // 使用ECharts绘制温湿度图表
      const ctx = uni.createCanvasContext('temperatureChart');
      
      // 简化版的图表绘制
      const width = 300;
      const height = 200;
      const padding = 20;
      
      // 绘制坐标轴
      ctx.setStrokeStyle('#e5e7eb');
      ctx.setLineWidth(1);
      ctx.moveTo(padding, padding);
      ctx.lineTo(padding, height - padding);
      ctx.lineTo(width - padding, height - padding);
      ctx.stroke();
      
      // 绘制温度曲线
      ctx.setStrokeStyle('#f97316');
      ctx.setLineWidth(2);
      const tempScale = (height - 2 * padding) / 10;
      const tempBase = 20;
      
      dataState.temperatureData.forEach((item, index) => {
        const x = padding + (index * (width - 2 * padding)) / (dataState.temperatureData.length - 1);
        const y = height - padding - (item.temp - tempBase) * tempScale;
        
        if (index === 0) {
          ctx.moveTo(x, y);
        } else {
          ctx.lineTo(x, y);
        }
      });
      ctx.stroke();
      
      // 绘制湿度曲线
      ctx.setStrokeStyle('#3b82f6');
      ctx.setLineWidth(2);
      const humidityScale = (height - 2 * padding) / 100;
      
      dataState.temperatureData.forEach((item, index) => {
        const x = padding + (index * (width - 2 * padding)) / (dataState.temperatureData.length - 1);
        const y = height - padding - item.humidity * humidityScale;
        
        if (index === 0) {
          ctx.moveTo(x, y);
        } else {
          ctx.lineTo(x, y);
        }
      });
      ctx.stroke();
      
      ctx.draw();
    } catch (error) {
      console.error('初始化图表失败:', error);
    }
  };
  
  /**
   * 更新图表
   */
  const updateChart = () => {
    // 根据选择的tab更新图表数据
    initChart();
  };
  
  /**
   * 加载数据
   */
  const loadData = async () => {
    try {
      // 这里可以调用API获取数据
      uni.showLoading({ title: '加载中...' });
      
      // 模拟数据加载
      setTimeout(() => {
        uni.hideLoading();
      }, 1000);
      
    } catch (error) {
      uni.hideLoading();
      uni.showToast({
        title: '加载失败',
        icon: 'none'
      });
      console.error('加载数据失败:', error);
    }
  };
  
  /**
   * 加载操作日志
   */
  const loadOperationLogs = async () => {
    try {
      uni.showLoading({ title: '加载日志中...' });
      
      // 这里应该从本地存储或API获取操作日志
      // 模拟获取日志数据
      setTimeout(() => {
        // 模拟日志数据
        const mockLogs = [
          { time: '2023-11-10 14:30:22', action: '设备开启', value: '主设备' },
          { time: '2023-11-10 13:45:11', action: '模式切换', value: '睡眠模式' },
          { time: '2023-11-10 10:20:05', action: '亮度调整', value: '亮度: 75%' },
          { time: '2023-11-10 09:15:30', action: '屏幕色温调整', value: '色温: 4500K' },
          { time: '2023-11-10 08:45:12', action: '设备关闭', value: '主设备' },
          { time: '2023-11-10 08:00:45', action: '设备开启', value: '主设备' }
        ];
        
        dataState.setOperationLogs(mockLogs);
        uni.hideLoading();
      }, 1000);
    } catch (error) {
      console.error('加载操作日志失败:', error);
      uni.hideLoading();
      uni.showToast({
        title: '加载日志失败',
        icon: 'none'
      });
    }
  };
  
  /**
   * 清空操作日志
   */
  const clearLogs = () => {
    uni.showModal({
      title: '确认清空',
      content: '确定要清空所有操作记录吗？',
      success: (res) => {
        if (res.confirm) {
          dataState.clearOperationLogs();
          // 这里应该同步到本地存储或API
          uni.showToast({
            title: '日志已清空',
            icon: 'success'
          });
        }
      }
    });
  };
  
  /**
   * 切换图表标签
   */
  const switchChartTab = (tab) => {
    dataState.setActiveTab(tab);
    updateChart();
  };
  
  /**
   * 切换页面
   */
  const switchTab = (tab) => {
    const pages = {
      home: '/pages/index/index',
      device: '/pages/device/control',
      manage: '/pages/device/manage',
      profile: '/pages/profile/profile'
    };
    
    if (pages[tab]) {
      if (tab === 'device') {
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
  
  // 生命周期钩子
  onMounted(() => {
    initChart();
    loadData();
  });
  
  onUnmounted(() => {
    // 清理操作
  });
  
  return {
    initChart,
    updateChart,
    loadData,
    loadOperationLogs,
    clearLogs,
    switchChartTab,
    switchTab
  };
};