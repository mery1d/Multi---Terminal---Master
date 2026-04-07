// 认证工具函数
export function getToken() {
  return uni.getStorageSync('token') || null;
}

export function setToken(token) {
  uni.setStorageSync('token', token);
}

export function removeToken() {
  uni.removeStorageSync('token');
}

export function getUserInfo() {
  const userInfo = uni.getStorageSync('userInfo');
  try {
    // 增强健壮性，检查类型后再解析
    if (userInfo) {
      if (typeof userInfo === 'string') {
        return JSON.parse(userInfo);
      } else if (typeof userInfo === 'object') {
        // 如果已经是对象，直接返回
        return userInfo;
      }
    }
    return null;
  } catch (error) {
    console.error('解析userInfo失败:', error);
    return null;
  }
}

export function setUserInfo(userInfo) {
  uni.setStorageSync('userInfo', JSON.stringify(userInfo));
}

export function removeUserInfo() {
  uni.removeStorageSync('userInfo');
}