// utils/request.js
import { getApiBaseUrl } from '../config/server.js';

// 动态获取基础URL
const getBaseUrl = () => {
  return getApiBaseUrl();
};

// 获取存储的token
function getToken() {
  try {
    const userInfo = uni.getStorageSync('userInfo');
    // 检查userInfo类型并正确解析
    if (typeof userInfo === 'string') {
      const parsedUserInfo = JSON.parse(userInfo);
      console.log('🔑 从JSON字符串解析的token:', parsedUserInfo?.token ? '已获取' : '未获取');
      return parsedUserInfo?.token || '';
    } else if (typeof userInfo === 'object' && userInfo !== null) {
      console.log('🔑 从对象获取的token:', userInfo?.token ? '已获取' : '未获取');
      return userInfo?.token || '';
    }
    console.log('🔑 未获取到有效的userInfo');
    return '';
  } catch (e) {
    console.error('❌ 解析token失败:', e);
    return '';
  }
}

export default function request(options) {
  return new Promise((resolve, reject) => {
    // 构建请求头
    const headers = {
      'Content-Type': 'application/json',
      ...options.header
    };

    // 添加token到请求头
    const token = getToken();
    if (token) {
      headers['Authorization'] = token;
    }

    const fullUrl = getBaseUrl() + options.url;
    console.log('请求URL:', fullUrl);
    console.log('请求方法:', options.method || 'GET');
    console.log('请求数据:', options.data);
    
    uni.request({
      url: fullUrl,
      method: options.method || 'GET',
      data: options.method === 'GET' ? {} : (options.data || {}),
      header: headers,
      withCredentials: true,
      success: (res) => {
        // 后端只要返回 HTTP 200 都认为请求成功
        if (res.statusCode === 200) {
          const data = res.data;
          
          // 统一处理401未登录状态
          if (data.code === 401) {
            uni.removeStorageSync('userInfo');
            uni.showToast({
              title: '登录已过期，请重新登录',
              icon: 'none'
            });
            setTimeout(() => {
              uni.redirectTo({ url: '/pages/login/login' });
            }, 1500);
            reject(data);
            return;
          }
          
          resolve(data);
        } else {
          uni.showToast({
            title: res.data?.message || '请求失败',
            icon: 'none'
          });
          reject(res.data);
        }
      },
      fail: (err) => {
        uni.showToast({
          title: '网络异常，请检查后端服务',
          icon: 'none'
        });
        reject(err);
      }
    });
  });
}
