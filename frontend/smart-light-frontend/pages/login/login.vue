<template>
  <view class="login-page">
    <!-- 应用图标及名称区域 -->
    <image class="app-logo" src="/static/logo.png"></image> 
    <text class="app-name">光联小站</text>
    <text class="app-desc">智能照明系统</text>

    <!-- 输入框区域 -->
    <view class="input-group">
      <view class="input-item">
        <text class="input-label">邮箱</text>
        <input 
          class="input-field" 
          type="email" 
          placeholder="请输入邮箱" 
          v-model="form.email"
        />
      </view>
      <view class="input-item">
        <text class="input-label">密码</text>
        <!-- 动态控制密码显示隐藏 -->
        <input 
          class="input-field" 
          :type="form.passwordVisible ? 'text' : 'password'" 
          placeholder="请输入密码" 
          v-model="form.password"
        />
        <image 
          class="eye-icon" 
          src="/static/eye.png" 
          @click="togglePasswordVisible"
        ></image> 
      </view>
    </view>

	<!-- 记住密码与忘记密码 -->
	<view class="extra-row">
	  <label class="checkbox-label">
		<checkbox 
		  class="remember-checkbox" 
		  :checked="form.remember"
		  @change="form.remember = $event.detail.value"
		/>记住密码
	  </label>
	  <text class="forgot-pwd" @click="goForgotPwd">忘记密码？</text>
	</view>

    <!-- 登录按钮 -->
    <button class="login-btn" @click="handleLogin">登录</button>

    <!-- 注册引导 -->
    <view class="register-guide">
      <text>没有账号？</text>
      <navigator url="/pages/register/register" class="register-link">立即注册</navigator>
    </view>
  </view>
</template>

<script setup>
import { ref, onMounted } from 'vue'
import request from '@/utils/request.js'  // 导入请求工具
import websocketService from '@/services/websocket-service.js'
import { setToken } from '@/utils/auth.js'

// 表单数据
const form = ref({
  email: '',
  password: '',
  remember: false,
  passwordVisible: false
})

// 切换密码可见性
const togglePasswordVisible = () => {
  form.value.passwordVisible = !form.value.passwordVisible
}

// 忘记密码处理函数
const goForgotPwd = () => {
  uni.showModal({
    title: '忘记密码',
    content: '请联系系统管理员重置密码或使用注册邮箱找回密码',
    showCancel: false
  })
}

// 页面加载时恢复保存的用户信息
  onMounted(() => {
    try {
      // 检查是否有保存的登录信息
      const savedLoginInfo = uni.getStorageSync('savedLoginInfo')
      if (savedLoginInfo && typeof savedLoginInfo === 'string') {
        const loginInfo = JSON.parse(savedLoginInfo)
        if (loginInfo.email && loginInfo.remember) {
          form.value.email = loginInfo.email
          form.value.password = loginInfo.password || ''
          form.value.remember = loginInfo.remember
        }
      }
    } catch (error) {
      console.error('恢复登录信息失败:', error)
    }
  })

// 登录方法
const handleLogin = async () => {
  if (!form.value.email.trim()) {
    return uni.showToast({ title: '请输入邮箱', icon: 'none' })
  }
  if (!form.value.password.trim()) {
    return uni.showToast({ title: '请输入密码', icon: 'none' })
  }
  const emailRegex = /^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,}$/
  if (!emailRegex.test(form.value.email)) {
    return uni.showToast({ title: '邮箱格式不正确', icon: 'none' })
  }

  try {
    uni.showLoading({ title: '登录中...' })

    const res = await request({
        url: '/api/auth/login',
        method: 'POST',
        data: {
          email: form.value.email,
          password: form.value.password
        }
      })

      uni.hideLoading()

      if (res.code === 200) {
        uni.showToast({ title: res.message || '登录成功' })

        // 保存用户信息到本地（转换为JSON字符串）
        const userInfo = {
          userId: res.data.user_id,
          username: res.data.username,
          email: res.data.email,
          token: res.data.token,
          refreshToken: res.data.refresh_token || res.data.refreshToken || ''
        }
        uni.setStorageSync('userInfo', JSON.stringify(userInfo))
        
        // 同时将token单独保存，确保getToken()函数能正确获取
        setToken(res.data.token)
        
        // 如果选择了记住密码，保存登录信息
        if (form.value.remember) {
          const savedLoginInfo = {
            email: form.value.email,
            password: form.value.password,
            remember: form.value.remember
          }
          uni.setStorageSync('savedLoginInfo', JSON.stringify(savedLoginInfo))
        } else {
          // 如果取消记住密码，清除保存的信息
          uni.removeStorageSync('savedLoginInfo')
        }
        
        // 注：不再在登录成功后立即初始化WebSocket连接
        // WebSocket连接将在首页获取设备列表且有设备的情况下由首页组件初始化
        console.log('🔄 登录成功，WebSocket连接将在获取设备列表后初始化')

        // 跳转到首页
        uni.reLaunch({ url: '/pages/index/index' })
      } else {
        uni.showToast({ title: res.message || '登录失败', icon: 'none' })
      }
  } catch (err) {
    uni.hideLoading()
    console.error('登录请求失败', err)
    uni.showToast({ title: '网络异常或接口错误', icon: 'none' })
  }
}
</script>


<style lang="scss">
.login-page {
  display: flex;
  flex-direction: column;
  align-items: center;
  padding: 40rpx;
  background-color: #fff;

  .app-logo {
    width: 120rpx;
    height: 120rpx;
    border-radius: 8rpx;
  }

  .app-name {
    font-size: 36rpx;
    font-weight: bold;
    margin-top: 20rpx;
  }

  .app-desc {
    font-size: 24rpx;
    color: #999;
    margin-top: 10rpx;
  }

  .input-group {
    width: 100%;
    margin-top: 60rpx;

    .input-item {
      display: flex;
      flex-direction: column;
      margin-bottom: 30rpx;

      .input-label {
        font-size: 24rpx;
        color: #333;
        margin-bottom: 10rpx;
      }

      .input-field {
        height: 60rpx;
        border: 1px solid #eee;
        border-radius: 8rpx;
        padding: 0 20rpx;
        font-size: 24rpx;
      }

      .eye-icon {
        width: 36rpx;
        height: 36rpx;
        align-self: flex-end;
        margin-top: -50rpx;
        margin-right: 20rpx;
        cursor: pointer; 
      }
    }
  }

  .extra-row {
    width: 100%;
    display: flex;
    justify-content: space-between;
    align-items: center;
    margin-top: -10rpx;

    .checkbox-label {
      display: flex;
      align-items: center;

      .remember-checkbox {
        margin-right: 10rpx;
      }
    }

    .forgot-pwd {
      color: #007aff;
      font-size: 24rpx;
      cursor: pointer; 
    }
  }

  .login-btn {
    width: 100%;
    height: 80rpx;
    line-height: 80rpx;
    text-align: center;
    background-color: #007aff;
    color: #fff;
    font-size: 32rpx;
    border-radius: 8rpx;
    margin-top: 40rpx;
  }

  .register-guide {
    margin-top: 30rpx;
    font-size: 24rpx;
    color: #666;

    .register-link {
      color: #007aff;
      margin-left: 10rpx;
    }
  }
}
</style>