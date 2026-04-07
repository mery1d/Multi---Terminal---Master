import { ref, reactive, computed } from 'vue';

/**
 * 数据页面状态管理组合式函数
 */
export const useDataState = () => {
  // 图表相关状态
  const activeTab = ref('24h');
  const chartTabs = reactive([
    { label: '24小时', value: '24h' },
    { label: '7天', value: '7d' },
    { label: '30天', value: '30d' }
  ]);
  const chartSubtitle = computed(() => {
    const tabMap = {
      '24h': '最近24小时',
      '7d': '最近7天',
      '30d': '最近30天'
    };
    return tabMap[activeTab.value] || '最近24小时';
  });
  
  // 温度湿度数据
  const temperatureData = reactive([
    { time: '00:00', temp: 22.5, humidity: 45 },
    { time: '04:00', temp: 21.8, humidity: 48 },
    { time: '08:00', temp: 23.2, humidity: 52 },
    { time: '12:00', temp: 24.5, humidity: 50 },
    { time: '16:00', temp: 25.1, humidity: 47 },
    { time: '20:00', temp: 24.2, humidity: 49 },
    { time: '24:00', temp: 23.8, humidity: 51 }
  ]);
  
  // 今日使用统计
  const todayStats = reactive({
    turnOnCount: 8,
    usageTime: '4小时20分'
  });
  
  // 模式使用频率
  const modeStats = reactive([
    { name: '阅读模式', percent: 45, color: '#3b82f6' },
    { name: '影院模式', percent: 30, color: '#f97316' },
    { name: '睡眠模式', percent: 25, color: '#8b5cf6' }
  ]);
  
  // 最近操作记录
  const recentOperations = reactive([
    { action: '亮度调整', value: '75%', time: '14:30' },
    { action: '模式切换', value: '睡眠模式', time: '13:45' },
    { action: '开关操作', value: '开启', time: '10:20' },
    { action: '亮度调整', value: '50%', time: '09:15' }
  ]);
  
  // 操作日志相关状态
  const logVisible = ref(false);
  const operationLogs = ref([]);
  
  // 方法
  const setActiveTab = (tab) => {
    activeTab.value = tab;
  };
  
  const toggleLogVisibility = () => {
    logVisible.value = !logVisible.value;
  };
  
  const setOperationLogs = (logs) => {
    operationLogs.value = logs;
  };
  
  const clearOperationLogs = () => {
    operationLogs.value = [];
  };
  
  return {
    // 图表相关
    activeTab,
    chartTabs,
    chartSubtitle,
    temperatureData,
    setActiveTab,
    
    // 统计数据
    todayStats,
    modeStats,
    recentOperations,
    
    // 操作日志
    logVisible,
    operationLogs,
    toggleLogVisibility,
    setOperationLogs,
    clearOperationLogs
  };
};