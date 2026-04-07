// 全局服务器配置文件
// 所有IP地址和端口配置都在这里统一管理

// 环境切换开关 - 'development': 开发环境, 'production': 生产环境
let FORCE_ENV = 'development'; // 'development' 或 'production'

// 地址模式切换开关 - true: 使用localhost(本机), false: 使用局域网地址
let USE_LOCALHOST = true; // true 或 false

// 开发环境配置
const DEV_CONFIG = {
  // API服务器
  API_BASE_URL: 'http://192.168.1.8:5000',
  
  // WebSocket服务器
  WS_BASE_URL: 'http://192.168.1.8:5000',
  WS_BASE_URL_SECURE: 'ws://192.168.1.8:5001',
  
  // 设备默认IP
  DEVICE_DEFAULT_IP: '192.168.1.75',
  
  // 本地开发备用
  LOCAL_API_BASE_URL: 'http://localhost:5000',
  LOCAL_WS_BASE_URL: 'http://localhost:5000',
  LOCAL_WS_BASE_URL_SECURE: 'ws://localhost:5001'
};

// 生产环境配置（可扩展）
const PROD_CONFIG = {
  API_BASE_URL: 'https://your-production-server.com',
  WS_BASE_URL: 'https://your-production-server.com',
  WS_BASE_URL_SECURE: 'wss://your-production-server.com/socket.io',
  DEVICE_DEFAULT_IP: '192.168.1.75'
};

// 获取当前环境配置
export const getServerConfig = () => {
  // 优先使用手动设置的环境
  if (FORCE_ENV === 'production') {
    console.log('环境: 生产环境 (手动设置)');
    return PROD_CONFIG;
  } else if (FORCE_ENV === 'development') {
    console.log('环境: 开发环境 (手动设置)');
    // 根据地址模式选择返回配置
    console.log('地址模式: ' + (USE_LOCALHOST ? 'localhost(本机)' : '局域网地址(192.168.1.8)'));
    return DEV_CONFIG;
  }
  
  // #ifdef H5
  // H5环境 - 根据域名判断
  const hostname = window.location.hostname;
  if (hostname === 'localhost' || hostname === '127.0.0.1') {
    console.log('环境: 开发环境 (H5域名判断)');
    console.log('地址模式: localhost(本机)');
    return DEV_CONFIG;
  }
  // #endif
  
  // #ifndef H5
  // 小程序/APP环境 - 默认使用开发配置
  console.log('环境: 开发环境 (APP环境默认)');
  console.log('地址模式: 局域网地址(192.168.1.7)');
  return DEV_CONFIG;
  // #endif
  
  // 默认返回开发配置
  console.log('环境: 开发环境 (默认)');
  console.log('地址模式: 局域网地址(192.168.1.7)');
  return DEV_CONFIG;
};

// 导出环境控制变量，以便在其他地方修改
export { FORCE_ENV, USE_LOCALHOST };

// 获取API基础URL
export const getApiBaseUrl = () => {
  const config = getServerConfig();
  // 根据地址模式选择URL
  if (USE_LOCALHOST) {
    console.log('API URL: ' + config.LOCAL_API_BASE_URL);
    return config.LOCAL_API_BASE_URL;
  } else {
    console.log('API URL: ' + config.API_BASE_URL);
    return config.API_BASE_URL;
  }
};

// 获取WebSocket基础URL
export const getWsBaseUrl = () => {
  const config = getServerConfig();
  // 根据地址模式选择URL
  if (USE_LOCALHOST) {
    console.log('WS Base URL: ' + config.LOCAL_WS_BASE_URL);
    return config.LOCAL_WS_BASE_URL;
  } else {
    console.log('WS Base URL: ' + config.WS_BASE_URL);
    return config.WS_BASE_URL;
  }
};

// 获取WebSocket安全URL
export const getWsSecureUrl = () => {
  const config = getServerConfig();
  // 根据地址模式选择URL
  if (USE_LOCALHOST) {
    console.log('WS Secure URL: ' + config.LOCAL_WS_BASE_URL_SECURE);
    return config.LOCAL_WS_BASE_URL_SECURE;
  } else {
    console.log('WS Secure URL: ' + config.WS_BASE_URL_SECURE);
    return config.WS_BASE_URL_SECURE;
  }
};

// 获取设备默认IP
export const getDeviceDefaultIp = () => {
  return getServerConfig().DEVICE_DEFAULT_IP;
};

// 快速切换IP地址的辅助函数
export const updateServerIp = (newIp) => {
  console.warn('⚠️ 更新服务器IP地址为:', newIp);
  DEV_CONFIG.API_BASE_URL = `http://${newIp}:5000`;
  DEV_CONFIG.WS_BASE_URL = `http://${newIp}:5000`;
  DEV_CONFIG.WS_BASE_URL_SECURE = `ws://${newIp}:5000/socket.io`;
  return DEV_CONFIG;
};

// 导出配置对象
export default {
  DEV_CONFIG,
  PROD_CONFIG,
  getServerConfig,
  getApiBaseUrl,
  getWsBaseUrl,
  getWsSecureUrl,
  getDeviceDefaultIp,
  updateServerIp
};