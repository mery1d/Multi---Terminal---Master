import App from './App'
import permission from './permission.js'
import websocketService from './services/websocket-service.js'

// #ifndef VUE3
import Vue from 'vue'
import './uni.promisify.adaptor'
Vue.config.productionTip = false
App.mpType = 'app'

// 安装路由权限验证
permission.install()

// 全局初始化WebSocket连接
  const initGlobalWebSocket = async () => {
    try {
      // 先检查是否有token
      const userInfo = uni.getStorageSync('userInfo');
      const token = userInfo?.token || null;
      
      // 只有在有token且未连接的情况下才尝试连接
      const status = websocketService.getConnectionState();
      if (!status.connected && token) {
        console.log('🌐 全局初始化WebSocket连接...');
        await websocketService.connect();
        console.log('✅ 全局WebSocket连接成功');
      } else if (!token) {
        console.log('⏳ 用户未登录，暂不初始化WebSocket连接');
      }
    } catch (error) {
      console.error('❌ 全局WebSocket连接失败:', error);
    }
  };
  
  // 注：WebSocket连接不再在应用启动时自动初始化
  // 改为在登录后获取设备列表且有设备的情况下，由首页组件调用initWebSocket
  console.log('📋 应用启动：WebSocket连接将在适当时候由组件初始化');

const app = new Vue({
  ...App
})
app.$mount()
// #endif

// #ifdef VUE3
import { createSSRApp } from 'vue'
export function createApp() {
  const app = createSSRApp(App)
  
  // 安装路由权限验证
  permission.install()
  
  // 全局初始化WebSocket连接
  const initGlobalWebSocket = async () => {
    try {
      // 先检查是否有token
      let userInfo = uni.getStorageSync('userInfo');
      console.log('🔍 全局初始化 - userInfo类型:', typeof userInfo);
      
      // 尝试获取token
      let token = null;
      if (typeof userInfo === 'string') {
        try {
          const parsedUserInfo = JSON.parse(userInfo);
          token = parsedUserInfo?.token || null;
          console.log('🔑 从JSON字符串解析的token:', token ? '已获取' : '未获取');
        } catch (parseError) {
          console.warn('⚠️ 解析userInfo失败:', parseError.message);
        }
      } else if (typeof userInfo === 'object' && userInfo !== null) {
        token = userInfo?.token || null;
        console.log('🔑 从对象获取的token:', token ? '已获取' : '未获取');
        // 强制将对象形式的userInfo转换为JSON字符串并重新存储
        console.log('🔄 强制将userInfo转换为JSON字符串格式');
        uni.setStorageSync('userInfo', JSON.stringify(userInfo));
      }
      
      // 只有在有token且未连接的情况下才尝试连接
      const status = websocketService.getConnectionState();
      if (!status.connected && token) {
        console.log('🌐 全局初始化WebSocket连接...');
        await websocketService.connect();
        console.log('✅ 全局WebSocket连接成功');
      } else if (!token) {
        console.log('⏳ 用户未登录，暂不初始化WebSocket连接');
      } else {
        console.log('🔄 WebSocket已连接，无需重复初始化');
      }
    } catch (error) {
      // 确保即使error是字符串也能正确处理
      const errorMessage = typeof error === 'string' ? error : error.message || String(error);
      console.error('❌ 全局WebSocket连接失败:', errorMessage);
      console.error('❌ 错误详情:', error);
    }
  };
  
  // 注：WebSocket连接不再在应用启动时自动初始化
  // 改为在登录后获取设备列表且有设备的情况下，由首页组件调用initWebSocket
  console.log('📋 应用启动：WebSocket连接将在适当时候由组件初始化');
  
  return {
    app
  }
}
// #endif