<template>
  <view class="profile-page">
    
    <!-- 内容区 -->
    <scroll-view class="content" scroll-y>
      <view class="profile-section">
        <!-- 用户信息 -->
        <view class="user-info-card">
          <view class="user-avatar">
            <text class="avatar-text">{{userName.charAt(0)}}</text>
          </view>
          <view class="user-details">
            <text class="user-name">{{userName}}</text>
            <text class="user-email">{{userEmail}}</text>
          </view>
          <view class="edit-profile" @tap="editProfile">
            <text class="edit-text">编辑资料</text>
          </view>
        </view>

        <!-- 账户信息 -->
        <view class="account-card">
          <text class="card-title">账户信息</text>
          <view class="account-list">
            <view class="account-item" @tap="goToAccountSettings">
              <view class="item-left">
                <text class="item-icon">👤</text>
                <text class="item-text">个人信息</text>
              </view>
              <text class="item-arrow">›</text>
            </view>
            <view class="account-item" @tap="goToSecuritySettings">
              <view class="item-left">
                <text class="item-icon">🔒</text>
                <text class="item-text">账号安全</text>
              </view>
              <text class="item-arrow">›</text>
            </view>
            <view class="account-item" @tap="goToNotificationSettings">
              <view class="item-left">
                <text class="item-icon">🔔</text>
                <text class="item-text">消息通知</text>
              </view>
              <text class="item-arrow">›</text>
            </view>
          </view>
        </view>

        <!-- 设备管理 -->
        <view class="device-card">
          <text class="card-title">设备管理</text>
          <view class="device-list">
            <view class="device-item" @tap="goToDeviceList">
              <view class="item-left">
                <text class="item-icon">💡</text>
                <text class="item-text">我的设备</text>
              </view>
              <text class="item-arrow">›</text>
            </view>
            <view class="device-item" @tap="goToDeviceSharing">
              <view class="item-left">
                <text class="item-icon">🤝</text>
                <text class="item-text">设备分享</text>
              </view>
              <text class="item-arrow">›</text>
            </view>
            <view class="device-item" @tap="goToDeviceGroups">
              <view class="item-left">
                <text class="item-icon">📁</text>
                <text class="item-text">设备分组</text>
              </view>
              <text class="item-arrow">›</text>
            </view>
          </view>
        </view>

        <!-- 帮助与支持 -->
        <view class="help-card">
          <text class="card-title">帮助与支持</text>
          <view class="help-list">
            <view class="help-item" @tap="goToHelpCenter">
              <view class="item-left">
                <text class="item-icon">❓</text>
                <text class="item-text">帮助中心</text>
              </view>
              <text class="item-arrow">›</text>
            </view>
            <view class="help-item" @tap="contactSupport">
              <view class="item-left">
                <text class="item-icon">💬</text>
                <text class="item-text">联系客服</text>
              </view>
              <text class="item-arrow">›</text>
            </view>
            <view class="help-item" @tap="goToFeedback">
              <view class="item-left">
                <text class="item-icon">💡</text>
                <text class="item-text">意见反馈</text>
              </view>
              <text class="item-arrow">›</text>
            </view>
            <view class="help-item" @tap="goToAbout">
              <view class="item-left">
                <text class="item-icon">ℹ️</text>
                <text class="item-text">关于我们</text>
              </view>
              <text class="item-arrow">›</text>
            </view>
          </view>
        </view>

        <!-- 系统设置 -->
        <view class="system-card">
          <text class="card-title">系统设置</text>
          <view class="system-list">
            <view class="system-item">
              <view class="item-left">
                <text class="item-icon">🌙</text>
                <text class="item-text">深色模式</text>
              </view>
              <switch 
                :checked="darkMode" 
                @change="onDarkModeChange"
                color="#f97316"
              />
            </view>
            <view class="system-item">
              <view class="item-left">
                <text class="item-icon">🌐</text>
                <text class="item-text">语言设置</text>
              </view>
              <text class="item-arrow">›</text>
            </view>
            <view class="system-item" @tap="clearCache">
              <view class="item-left">
                <text class="item-icon">🗑️</text>
                <text class="item-text">清除缓存</text>
              </view>
              <text class="item-arrow">›</text>
            </view>
          </view>
        </view>

        <!-- 退出登录 -->
        <view class="logout-section">
          <button class="logout-btn" @tap="logout">退出登录</button>
        </view>
      </view>
    </scroll-view>
  </view>
</template>

<script>
export default {
  data() {
    return {
      userName: '张三',
      userEmail: 'zhangsan@example.com',
      darkMode: false
    }
  },
  
  onLoad() {
    this.loadUserInfo()
  },
  
  methods: {
    async loadUserInfo() {
      try {
        // 从本地存储获取用户信息
        const userInfo = uni.getStorageSync('userInfo')
        if (userInfo) {
          this.userName = userInfo.name || '用户'
          this.userEmail = userInfo.email || ''
        }
      } catch (error) {
        console.error('加载用户信息失败:', error)
      }
    },
    
    editProfile() {
      uni.navigateTo({
        url: '/pages/profile/edit'
      })
    },
    
    goToAccountSettings() {
      uni.navigateTo({
        url: '/pages/profile/account'
      })
    },
    
    goToSecuritySettings() {
      uni.navigateTo({
        url: '/pages/profile/security'
      })
    },
    
    goToNotificationSettings() {
      uni.navigateTo({
        url: '/pages/profile/notification'
      })
    },
    
    goToDeviceList() {
      uni.navigateTo({
        url: '/pages/device/list'
      })
    },
    
    goToDeviceSharing() {
      uni.navigateTo({
        url: '/pages/device/sharing'
      })
    },
    
    goToDeviceGroups() {
      uni.navigateTo({
        url: '/pages/device/groups'
      })
    },
    
    goToHelpCenter() {
      uni.navigateTo({
        url: '/pages/help/center'
      })
    },
    
    contactSupport() {
      // 打开客服聊天或拨打电话
      uni.makePhoneCall({
        phoneNumber: '400-123-4567'
      })
    },
    
    goToFeedback() {
      uni.navigateTo({
        url: '/pages/help/feedback'
      })
    },
    
    goToAbout() {
      uni.navigateTo({
        url: '/pages/help/about'
      })
    },
    
    onDarkModeChange(e) {
      this.darkMode = e.detail.value
      // 切换深色模式
      uni.setStorageSync('darkMode', this.darkMode)
    },
    
    clearCache() {
      uni.showModal({
        title: '清除缓存',
        content: '确定要清除应用缓存吗？',
        success: (res) => {
          if (res.confirm) {
            uni.showLoading({ title: '清除中...' })
            
            // 清除本地存储的缓存数据
            uni.clearStorageSync()
            
            setTimeout(() => {
              uni.hideLoading()
              uni.showToast({
                title: '清除成功',
                icon: 'success'
              })
            }, 1000)
          }
        }
      })
    },
    
    logout() {
      uni.showModal({
        title: '退出登录',
        content: '确定要退出登录吗？',
        success: (res) => {
          if (res.confirm) {
            uni.showLoading({ title: '退出中...' })
            
            // 清除用户信息和token
            uni.removeStorageSync('userInfo')
            uni.removeStorageSync('token')
            
            setTimeout(() => {
              uni.hideLoading()
              uni.reLaunch({
                url: '/pages/login/login'
              })
            }, 1000)
          }
        }
      })
    },
    
    switchTab(tab) {
      const pages = {
        home: '/pages/index/index',
        device: '/pages/device/control',
        data: '/pages/data/monitor',
        manage: '/pages/device/manage'
      }
      
      if (pages[tab]) {
        if (tab === 'device' || tab === 'data' || tab === 'manage') {
          uni.navigateTo({
            url: pages[tab]
          })
        } else {
          uni.switchTab({
            url: pages[tab]
          })
        }
      }
    }
  }
}
</script>

<style lang="scss">
.profile-page {
  display: flex;
  flex-direction: column;
  height: 100vh;
  background-color: #f9fafb;
  width: 100%;
  box-sizing: border-box;
  margin-bottom: 10rpx;
}

.header {
  background: white;
  border-bottom: 1px solid #e5e7eb;
  padding: 0 32rpx;
  
  .title {
    display: block;
    text-align: center;
    font-size: 36rpx;
    font-weight: 600;
    color: #111827;
    line-height: 112rpx;
  }
}

.content {
  flex: 1;
  padding: 0rpx 32rpx;
  padding-top: 13rpx;
  width: 100%;
  box-sizing: border-box;
}

.user-info-card, .account-card, .device-card, .help-card, .system-card {
  background: white;
  border-radius: 24rpx;
  padding: 32rpx;
  margin-bottom: 32rpx;
  box-shadow: 0 2px 8px rgba(0, 0, 0, 0.05);
  width: 100%;
  box-sizing: border-box;
}

.user-info-card {
  display: flex;
  align-items: center;
  
  .user-avatar {
    width: 120rpx;
    height: 120rpx;
    background: #f97316;
    border-radius: 50%;
    display: flex;
    align-items: center;
    justify-content: center;
    margin-right: 32rpx;
    
    .avatar-text {
      color: white;
      font-size: 48rpx;
      font-weight: 600;
    }
  }
  
  .user-details {
    flex: 1;
    
    .user-name {
      display: block;
      font-size: 36rpx;
      font-weight: 600;
      color: #111827;
      margin-bottom: 8rpx;
    }
    
    .user-email {
      font-size: 28rpx;
      color: #6b7280;
    }
  }
  
  .edit-profile {
    .edit-text {
      font-size: 28rpx;
      color: #f97316;
    }
  }
}

.card-title {
  font-size: 32rpx;
  font-weight: 600;
  color: #111827;
  margin-bottom: 32rpx;
  display: block;
}

.account-list, .device-list, .help-list, .system-list {
  .account-item, .device-item, .help-item, .system-item {
    display: flex;
    justify-content: space-between;
    align-items: center;
    padding: 32rpx 0;
    border-bottom: 1px solid #f3f4f6;
    
    &:last-child {
      border-bottom: none;
    }
    
    .item-left {
      display: flex;
      align-items: center;
      
      .item-icon {
        font-size: 40rpx;
        margin-right: 24rpx;
      }
      
      .item-text {
        font-size: 28rpx;
        color: #111827;
      }
    }
    
    .item-arrow {
      font-size: 36rpx;
      color: #9ca3af;
    }
  }
}

.logout-section {
  margin-top: 64rpx;
  margin-bottom: 160rpx;
  
  .logout-btn {
    width: 100%;
    height: 88rpx;
    background: #ef4444;
    color: white;
    border: none;
    border-radius: 44rpx;
    font-size: 32rpx;
    font-weight: 500;
  }
}

.footer {
  height: 160rpx;
  background: white;
  border-top: 1px solid #e5e7eb;
  display: flex;
  justify-content: space-around;
  align-items: center;
  
  .nav-item {
    display: flex;
    flex-direction: column;
    align-items: center;
    
    &.active {
      color: #f97316;
    }
    
    .nav-icon {
      font-size: 48rpx;
      margin-bottom: 8rpx;
    }
    
    .nav-text {
      font-size: 24rpx;
    }
  }
}
</style>