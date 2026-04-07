// 路由权限验证
class RoutePermission {
  constructor() {
    this.whiteList = [
      '/pages/login/login',
      '/pages/register/register',
      '/pages/websocket-test/websocket-test',
      '/pages/websocket-test-socketio/websocket-test-socketio'
    ]
  }

  // 检查是否需要登录
  needAuth(path) {
    return !this.whiteList.includes(path)
  }

  // 获取token
  getToken() {
    try {
      const userInfo = uni.getStorageSync('userInfo');
      // 检查userInfo类型并正确解析
      if (typeof userInfo === 'string') {
        const parsedUserInfo = JSON.parse(userInfo);
        return parsedUserInfo?.token || null;
      } else if (typeof userInfo === 'object' && userInfo !== null) {
        return userInfo?.token || null;
      }
      return null;
    } catch (error) {
      console.error('解析token失败:', error);
      return null;
    }
  }

  // 检查登录状态
  checkLogin() {
    const token = this.getToken()
    return !!token
  }

  // 跳转到登录页
  redirectToLogin() {
    uni.reLaunch({
      url: '/pages/login/login'
    })
  }

  // 路由守卫
  install() {
    // 监听应用启动
    uni.addInterceptor('navigateTo', {
      invoke: (options) => {
        if (this.needAuth(options.url) && !this.checkLogin()) {
          this.redirectToLogin()
          return false
        }
        return true
      }
    })

    // 监听tabBar切换
    uni.addInterceptor('switchTab', {
      invoke: (options) => {
        if (this.needAuth(options.url) && !this.checkLogin()) {
          this.redirectToLogin()
          return false
        }
        return true
      }
    })

    // 监听重定向
    uni.addInterceptor('redirectTo', {
      invoke: (options) => {
        if (this.needAuth(options.url) && !this.checkLogin()) {
          this.redirectToLogin()
          return false
        }
        return true
      }
    })

    // 监听reLaunch
    uni.addInterceptor('reLaunch', {
      invoke: (options) => {
        if (this.needAuth(options.url) && !this.checkLogin()) {
          this.redirectToLogin()
          return false
        }
        return true
      }
    })
  }
}

export default new RoutePermission()