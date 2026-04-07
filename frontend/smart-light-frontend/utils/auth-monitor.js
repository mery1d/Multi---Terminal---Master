// 认证状态监听器
// 用于监听用户登录/登出状态变化，自动处理WebSocket连接

import websocketService from '@/services/websocket-service.js'

class AuthMonitor {
  constructor() {
    this.isMonitoring = false
    this.checkInterval = null
  }

  // 开始监听认证状态
  start() {
    if (this.isMonitoring) return
    
    this.isMonitoring = true
    console.log('🔍 开始监听认证状态...')
    
    // 立即检查一次
    this.checkAuthStatus()
    
    // 改为在应用显示时检查，而不是持续轮询
    // 通过App.vue的生命周期钩子来处理
  }

  // 停止监听
  stop() {
    if (!this.isMonitoring) return
    
    this.isMonitoring = false
    if (this.checkInterval) {
      clearInterval(this.checkInterval)
      this.checkInterval = null
    }
    console.log('🔍 停止监听认证状态')
  }

  // 检查认证状态
  async checkAuthStatus() {
    try {
      // 使用动态导入避免require问题
      const authModule = await import('@/utils/auth.js')
      const token = authModule.getToken ? authModule.getToken() : authModule.default?.getToken?.()
      const status = websocketService.getConnectionState()
      
      if (token && !status.connected) {
        // 用户已登录但WebSocket未连接
        console.log('🔄 检测到用户登录，自动连接WebSocket...')
        await websocketService.initAfterLogin()
      } else if (!token && status.connected) {
        // 用户未登录但WebSocket已连接
        console.log('🔌 检测到用户登出，断开WebSocket连接...')
        websocketService.disconnect()
      }
    } catch (error) {
      console.error('检查认证状态失败:', error)
    }
  }

  // 手动触发登录后初始化
  async onUserLogin() {
    try {
      console.log('👤 用户登录事件触发')
      await websocketService.initAfterLogin()
    } catch (error) {
      console.error('用户登录后WebSocket初始化失败:', error)
    }
  }

  // 手动触发登出后清理
  async onUserLogout() {
    try {
      console.log('👤 用户登出事件触发')
      websocketService.disconnect()
    } catch (error) {
      console.error('用户登出后WebSocket清理失败:', error)
    }
  }
}

// 创建单例实例
const authMonitor = new AuthMonitor()

// 导出实例
export default authMonitor

// 导出便捷方法
export const startAuthMonitor = () => authMonitor.start()
export const stopAuthMonitor = () => authMonitor.stop()
export const onUserLogin = () => authMonitor.onUserLogin()
export const onUserLogout = () => authMonitor.onUserLogout()