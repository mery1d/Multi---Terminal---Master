// 页面权限检查mixin
export const authCheckMixin = {
  onShow() {
    this.checkAuthStatus()
  },
  
  methods: {
    checkAuthStatus() {
      const userInfo = uni.getStorageSync('userInfo')
      const currentPages = getCurrentPages()
      const currentPage = currentPages[currentPages.length - 1]
      const currentRoute = `/${currentPage.route}`
      
      // 白名单页面不需要检查
      const whiteList = [
        '/pages/login/login',
        '/pages/register/register',
        '/pages/websocket-test/websocket-test',
        '/pages/websocket-test-socketio/websocket-test-socketio'
      ]
      
      if (!whiteList.includes(currentRoute) && !userInfo?.token) {
        uni.reLaunch({
          url: '/pages/login/login'
        })
      }
    },
    
    // 退出登录
    logout() {
      uni.removeStorageSync('userInfo')
      uni.removeStorageSync('token')
      uni.reLaunch({
        url: '/pages/login/login'
      })
    }
  }
}