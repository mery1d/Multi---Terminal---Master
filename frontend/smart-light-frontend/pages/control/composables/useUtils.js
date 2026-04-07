// 转换时间选项为秒数
const convertTimeOptionToSeconds = (timeOption) => {
  const timeMap = {
    '5分钟': 5 * 60,
    '10分钟': 10 * 60,
    '15分钟': 15 * 60,
    '30分钟': 30 * 60,
    '1小时': 60 * 60,
    '2小时': 2 * 60 * 60,
    '3小时': 3 * 60 * 60,
    '4小时': 4 * 60 * 60,
    '5小时': 5 * 60 * 60,
    '6小时': 6 * 60 * 60,
    '8小时': 8 * 60 * 60,
    '12小时': 12 * 60 * 60,
    '24小时': 24 * 60 * 60,
    '永不': 0
  };
  
  return timeMap[timeOption] || 0;
};

// 获取场景模式对应的标签
const getSceneModeLabel = (mode) => {
  const modeMap = {
    'normal': '普通模式',
    'breath': '呼吸模式',
    'rainbow': '彩虹模式',
    'strobe': '频闪模式'
  };
  
  return modeMap[mode] || '未知模式';
};

// 格式化时间
const formatTime = (date) => {
  const d = new Date(date);
  const hours = d.getHours().toString().padStart(2, '0');
  const minutes = d.getMinutes().toString().padStart(2, '0');
  const seconds = d.getSeconds().toString().padStart(2, '0');
  
  return `${hours}:${minutes}:${seconds}`;
};

// 格式化日期时间
const formatDateTime = (date) => {
  const d = new Date(date);
  const year = d.getFullYear();
  const month = (d.getMonth() + 1).toString().padStart(2, '0');
  const day = d.getDate().toString().padStart(2, '0');
  const hours = d.getHours().toString().padStart(2, '0');
  const minutes = d.getMinutes().toString().padStart(2, '0');
  const seconds = d.getSeconds().toString().padStart(2, '0');
  
  return `${year}-${month}-${day} ${hours}:${minutes}:${seconds}`;
};

// 生成唯一ID
const generateId = () => {
  return Date.now().toString(36) + Math.random().toString(36).substr(2);
};

// 防抖函数
const debounce = (func, wait) => {
  let timeout;
  return function executedFunction(...args) {
    const later = () => {
      clearTimeout(timeout);
      func(...args);
    };
    clearTimeout(timeout);
    timeout = setTimeout(later, wait);
  };
};

// 节流函数
const throttle = (func, limit) => {
  let inThrottle;
  return function() {
    const args = arguments;
    const context = this;
    if (!inThrottle) {
      func.apply(context, args);
      inThrottle = true;
      setTimeout(() => inThrottle = false, limit);
    }
  };
};

// 计算亮度对应的显示值
const calculateBrightnessDisplay = (brightness) => {
  // 可以根据需要调整亮度的显示逻辑
  return brightness;
};

// 检查设备是否在线
const isDeviceOnline = (device) => {
  return device && device.online === true;
};

// 检查设备是否连接
const isDeviceConnected = (device) => {
  return device && device.connected === true;
};

// 检查设备是否已开启
const isDevicePowerOn = (device) => {
  return device && device.power_on === true;
};

// 获取设备状态图标
const getDeviceStatusIcon = (device) => {
  if (isDeviceOnline(device)) {
    if (isDevicePowerOn(device)) {
      return 'poweron';
    }
    return 'online';
  }
  return 'offline';
};

// 获取设备状态文本
const getDeviceStatusText = (device) => {
  if (isDeviceOnline(device)) {
    if (isDevicePowerOn(device)) {
      return '运行中';
    }
    return '待机';
  }
  return '离线';
};

// 获取设备状态颜色
const getDeviceStatusColor = (device) => {
  if (isDeviceOnline(device)) {
    if (isDevicePowerOn(device)) {
      return '#4CD964'; // 绿色
    }
    return '#5AC8FA'; // 蓝色
  }
  return '#CCCCCC'; // 灰色
};

// 验证设备SN格式
const isValidDeviceSN = (sn) => {
  // 简单的SN格式验证，根据实际需求调整
  return sn && typeof sn === 'string' && sn.length >= 6;
};

// 格式化温度显示
const formatTemperature = (temperature) => {
  return `${temperature}°C`;
};

// 格式化湿度显示
const formatHumidity = (humidity) => {
  return `${humidity}%`;
};

// 格式化百分比显示
const formatPercentage = (value) => {
  return `${value}%`;
};

// 格式化数值为固定小数位数
const formatNumber = (value, decimals = 2) => {
  return Number(value).toFixed(decimals);
};

// 生成操作日志消息
const generateLogMessage = (operation, details) => {
  return {
    id: generateId(),
    time: new Date(),
    operation,
    details
  };
};

// 检查是否在有效范围内
const isInRange = (value, min, max) => {
  return value >= min && value <= max;
};

// 限制数值在指定范围内
const clamp = (value, min, max) => {
  return Math.min(Math.max(value, min), max);
};

// 比较两个对象是否相等（浅比较）
const shallowEqual = (objA, objB) => {
  if (objA === objB) {
    return true;
  }
  
  if (typeof objA !== 'object' || objA === null ||
      typeof objB !== 'object' || objB === null) {
    return false;
  }
  
  const keysA = Object.keys(objA);
  const keysB = Object.keys(objB);
  
  if (keysA.length !== keysB.length) {
    return false;
  }
  
  // 检查objA的每个key是否在objB中，并且值相等
  for (let key of keysA) {
    if (!keysB.includes(key) || objA[key] !== objB[key]) {
      return false;
    }
  }
  
  return true;
};

// 深拷贝对象
const deepClone = (obj) => {
  if (obj === null || typeof obj !== 'object') {
    return obj;
  }
  
  if (obj instanceof Date) {
    return new Date(obj.getTime());
  }
  
  if (obj instanceof Array) {
    return obj.map(item => deepClone(item));
  }
  
  if (typeof obj === 'object') {
    const clonedObj = {};
    for (let key in obj) {
      if (obj.hasOwnProperty(key)) {
        clonedObj[key] = deepClone(obj[key]);
      }
    }
    return clonedObj;
  }
};

export function useUtils() {
  return {
    // 时间转换工具
    convertTimeOptionToSeconds,
    
    // 模式工具
    getSceneModeLabel,
    
    // 时间格式化工具
    formatTime,
    formatDateTime,
    
    // ID生成工具
    generateId,
    
    // 函数工具
    debounce,
    throttle,
    
    // 设备状态检查工具
    isDeviceOnline,
    isDeviceConnected,
    isDevicePowerOn,
    getDeviceStatusIcon,
    getDeviceStatusText,
    getDeviceStatusColor,
    
    // 验证工具
    isValidDeviceSN,
    
    // 格式化工具
    calculateBrightnessDisplay,
    formatTemperature,
    formatHumidity,
    formatPercentage,
    formatNumber,
    
    // 日志工具
    generateLogMessage,
    
    // 数值处理工具
    isInRange,
    clamp,
    
    // 对象处理工具
    shallowEqual,
    deepClone
  };
}