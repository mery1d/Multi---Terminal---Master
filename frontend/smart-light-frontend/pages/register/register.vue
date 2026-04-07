<template>
  <view class="container">
    <view class="form">
      <view class="title">用户注册</view>

      <!-- 用户名 -->
      <input class="input" type="text" placeholder="请输入用户名" v-model="form.username" />

      <!-- 邮箱 -->
      <input class="input" type="text" placeholder="请输入邮箱" v-model="form.email" />

      <!-- 密码 -->
      <input class="input" type="password" placeholder="请输入密码" v-model="form.password" />

      <!-- 确认密码 -->
      <input class="input" type="password" placeholder="请再次输入密码" v-model="form.confirmPassword" />

      <!-- 验证码输入 + 获取按钮 -->
      <view class="captcha-box">
        <input class="captcha-input" type="text" placeholder="请输入邮箱验证码" v-model="form.captcha" />
        <button class="captcha-btn" :disabled="countdown > 0" @click="getCaptcha">
          {{ countdown > 0 ? countdown + 's后重试' : '获取验证码' }}
        </button>
      </view>

      <!-- 用户协议 -->
      <view class="agreement">
        <checkbox-group @change="e => form.agree = e.detail.value.length > 0">
          <checkbox value="1" :checked="form.agree" />
        </checkbox-group>
        <text>我已阅读并同意《用户协议》</text>
      </view>

      <!-- 注册按钮 -->
      <button class="submit-btn" @click="handleRegister">注册</button>

      <!-- 已有账号跳转登录 -->
      <view class="login-guide">
        <text>已有账号？</text>
        <text class="login-link" @click="goLogin">立即登录</text>
      </view>
    </view>
  </view>
</template>

<script setup>
import { ref } from 'vue'
import request from '@/utils/request.js'

const form = ref({
  username: '',
  email: '',
  password: '',
  confirmPassword: '',
  captcha: '',
  agree: false
})

const countdown = ref(0)
let timer = null

// 获取验证码
const getCaptcha = async () => {
  if (!form.value.email) return uni.showToast({ title: '请输入邮箱', icon: 'none' })

  const emailRegex = /^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,}$/
  if (!emailRegex.test(form.value.email)) return uni.showToast({ title: '邮箱格式不正确', icon: 'none' })

  try {
    uni.showLoading({ title: '发送中...' })
    const res = await request({
      url: '/api/auth/captcha',
      method: 'POST',
      data: { email: form.value.email }
    })
    uni.hideLoading()

    if (res.code === 200) {
      uni.showToast({ title: res.message || '验证码已发送' })
      startCountdown()
    } else {
      uni.showToast({ title: res.message || '发送失败', icon: 'none' })
    }
  } catch (err) {
    uni.hideLoading()
    console.error('获取验证码失败', err)
    uni.showToast({ title: '网络异常或接口错误', icon: 'none' })
  }
}

// 倒计时
const startCountdown = () => {
  countdown.value = 60
  timer = setInterval(() => {
    countdown.value--
    if (countdown.value <= 0) {
      clearInterval(timer)
      timer = null
    }
  }, 1000)
}

// 注册
const handleRegister = async () => {
  if (!form.value.username) return uni.showToast({ title: '请输入用户名', icon: 'none' })
  if (!form.value.email) return uni.showToast({ title: '请输入邮箱', icon: 'none' })

  const emailRegex = /^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,}$/
  if (!emailRegex.test(form.value.email)) return uni.showToast({ title: '邮箱格式不正确', icon: 'none' })

  if (!form.value.password) return uni.showToast({ title: '请输入密码', icon: 'none' })
  if (form.value.password !== form.value.confirmPassword) return uni.showToast({ title: '两次密码不一致', icon: 'none' })
  if (!form.value.captcha) return uni.showToast({ title: '请输入验证码', icon: 'none' })
  if (!form.value.agree) return uni.showToast({ title: '请同意用户协议', icon: 'none' })

  try {
    uni.showLoading({ title: '注册中...' })
    const res = await request({
      url: '/api/auth/register',
      method: 'POST',
      data: {
        username: form.value.username,
        email: form.value.email,
        password: form.value.password,
        captcha: form.value.captcha
      }
    })
    uni.hideLoading()

    if (res.code === 200) {
      uni.showToast({ title: res.message || '注册成功' })
        setTimeout(() => uni.redirectTo({ url: '/pages/login/login' }), 1500)
    } else {
      uni.showToast({ title: res.message || '注册失败', icon: 'none' })
    }
  } catch (err) {
    uni.hideLoading()
    console.error('注册失败', err)
    uni.showToast({ title: '网络异常或接口错误', icon: 'none' })
  }
}

// 跳转登录
const goLogin = () => {
  uni.redirectTo({ url: '/pages/login/login' })
}

</script>

<style scoped>
.container {
  display: flex;
  justify-content: center;
  padding: 40rpx;
}
.form {
  width: 100%;
  max-width: 600rpx;
}
.title {
  font-size: 40rpx;
  text-align: center;
  margin-bottom: 40rpx;
}
.input {
  width: 100%;
  padding: 20rpx;
  border: 1px solid #ddd;
  border-radius: 12rpx;
  margin-bottom: 20rpx;
  font-size: 28rpx;
}
.captcha-box {
  display: flex;
  align-items: center;
  margin-bottom: 20rpx;
}
.captcha-input {
  flex: 1;
  padding: 20rpx;
  border: 1px solid #ddd;
  border-radius: 12rpx;
  font-size: 28rpx;
}
.captcha-btn {
  margin-left: 20rpx;
  padding: 20rpx;
  border-radius: 12rpx;
  font-size: 26rpx;
  background-color: #007aff;
  color: #fff;
}
.agreement {
  display: flex;
  align-items: center;
  margin-bottom: 30rpx;
  font-size: 26rpx;
  color: #666;
}
.submit-btn {
  width: 100%;
  padding: 20rpx;
  background-color: #007aff;
  color: #fff;
  border-radius: 12rpx;
  font-size: 32rpx;
}
.login-guide {
  margin-top: 20rpx;
  font-size: 26rpx;
  color: #666;
  text-align: center;
}
.login-link {
  color: #007aff;
  margin-left: 10rpx;
  cursor: pointer;
}
</style>
