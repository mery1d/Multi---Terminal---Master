// 统一的WebSocket服务 - 原生WebSocket实现（基于测试代码完全重构）
import { getToken, getUserInfo, setToken, setUserInfo } from '../utils/auth.js';
import { getWsSecureUrl } from '../config/server.js';
import request from '../utils/request.js';

/**
 * WebSocket服务封装类
 * 支持H5原生WebSocket和uni-app的uni.connectSocket
 * 功能包括：自动重连、心跳检测、消息队列、设备订阅管理、事件分发等
 */
class WebSocketService {
  constructor() {
    /** WebSocket实例 */
    this.socket = null;
    /** 连接状态标识 */
    this.connected = false;
    /** 认证状态标识 */
    this.authenticated = false;
    /** 重连定时器 */
    this.reconnectTimer = null;
    /** 当前重连尝试次数 */
    this.reconnectAttempts = 0;
    /** 最大重连尝试次数 */
    this.maxReconnectAttempts = 5;
    /** 基础重连延迟时间（毫秒） */
    this.reconnectDelay = 3000;
    /** 事件处理器映射表，存储事件名与对应回调函数集合 */
    this.eventHandlers = new Map();
    /** 已订阅的设备序列号集合 */
    this.deviceSubscriptions = new Set();
    /** 心跳检测定时器 */
    this.heartbeatTimer = null;
    /** 心跳检测间隔（毫秒） */
    this.heartbeatInterval = 30000; // 30秒
    
    /** 消息队列，用于存储连接建立前需要发送的消息 */
    this.messageQueue = [];
    
    /** 环境判断：是否为H5环境（区分原生WebSocket和uni-app的实现） */
    this.isH5 = typeof WebSocket !== "undefined";
  }

  /**
   * 连接WebSocket服务器
   * @returns {Promise} 连接成功时resolve，失败时reject
   */
  async connect() {
    // 如果已连接且已认证，则无需重复连接
    if (this.connected && this.authenticated) {
      console.log('WebSocket已连接并认证，无需重复连接');
      return Promise.resolve();
    }

    // 清理旧连接
    this.disconnect();

    try {
      // 尝试获取认证token（优先从token键获取）
      let token = await this.ensureValidToken();
      
      // 如果仍未获取到token，抛出错误
      if (!token) {
        throw new Error('未找到认证Token');
      }
      
      // 检查token格式是否正确
      if (typeof token !== 'string' || token.trim() === '') {
        throw new Error('无效的Token格式');
      }

      // 获取WebSocket服务器地址（从配置或默认值）
      const socketUrl = getWsSecureUrl() || 'ws://192.168.1.10:5001';
      console.log(`🔌 正在连接到 WebSocket 服务器: ${socketUrl}`);

      return new Promise((resolve, reject) => {
        if (this.isH5) {
          // H5环境使用原生WebSocket
          try {
            this.socket = new WebSocket(socketUrl);

            // 连接成功回调
            this.socket.onopen = () => {
              this.connected = true;
              this.reconnectAttempts = 0;
              console.log(`✅ WebSocket连接成功！ (${new Date().toLocaleTimeString()})`);
              this.startHeartbeat(); // 启动心跳检测
               
              // 发送认证信息
              const authMessage = { token: token };
              this.socket.send(JSON.stringify(authMessage));
              console.log(`➡️ Token已发送 (${new Date().toLocaleTimeString()})`);
                
              // 连接成功后发送队列中的消息
              this.flushMessageQueue();
              this.emit('connection_status_changed', { connected: true });
              // 通知连接状态变化
              this.notifyConnectionStatusChange();
              resolve();
            };

            // 接收消息处理
            this.socket.onmessage = (event) => this.handleMessage(event.data);

            // 连接关闭处理
            this.socket.onclose = (event) => {
              this.connected = false;
              this.authenticated = false;
              console.log(`❌ 连接已关闭 (${new Date().toLocaleTimeString()})\n代码: ${event.code}, 原因: ${event.reason || '无'}`);
              this.emit('connection_status_changed', { connected: false, reason: event.reason });
              // 通知连接状态变化
              this.notifyConnectionStatusChange();
              
              // 自动重连（非用户主动断开且未超过最大重连次数）
              if (event.code !== 1000 && this.reconnectAttempts < this.maxReconnectAttempts) {
                this.scheduleReconnect();
              } else {
                this.reconnectAttempts = 0;
              }
              this.socket = null;
            };

            // 连接错误处理
            this.socket.onerror = (error) => {
              this.connected = false;
              this.authenticated = false;
              console.error(`❌ WebSocket错误 (${new Date().toLocaleTimeString()})`, error);
              // 构建可序列化的错误对象
              const serializableError = {
                message: error.message || String(error),
                code: error.code || 'unknown',
                stack: error.stack || ''
              };
              this.emit('connection_error', serializableError);
              reject(new Error(serializableError.message));
            };
          } catch (err) {
            this.connected = false;
            console.error("连接失败: ", err.message);
            reject(err);
          }
        } else {
          // App/小程序环境使用uni.connectSocket
          this.socket = uni.connectSocket({
            url: socketUrl,
            success: () => console.log("✅ uni.connectSocket 调用成功"),
            fail: (err) => {
              console.error("❌ uni.connectSocket 调用失败", err);
              this.emit('connection_error', err);
              reject(err);
            },
          });

          // 连接成功回调
          this.socket.onOpen(() => {
            this.connected = true;
            this.reconnectAttempts = 0;
            console.log(`✅ App/小程序 WebSocket连接成功！ (${new Date().toLocaleTimeString()})`);
            this.startHeartbeat(); // 启动心跳检测

            // 发送认证信息
            const authMessage = { token: token };
            this.socket.send({
              data: JSON.stringify(authMessage),
              success: () => console.log(`➡️ Token已发送 (${new Date().toLocaleTimeString()})`),
              fail: (err) => console.error("❌ 认证消息发送失败: ", JSON.stringify(err))
            });
            
            // 连接成功后发送队列中的消息
            this.flushMessageQueue();
            this.emit('connection_status_changed', { connected: true });
            // 通知连接状态变化
            this.notifyConnectionStatusChange();
            resolve();
          });

          // 接收消息处理
          this.socket.onMessage((res) => this.handleMessage(res.data));

          // 连接关闭处理
          this.socket.onClose((event) => {
            this.connected = false;
            this.authenticated = false;
            console.log(`❌ 连接已关闭 (${new Date().toLocaleTimeString()})\n代码: ${event.code}, 原因: ${event.reason || '无'}`);
            this.emit('connection_status_changed', { connected: false, reason: event.reason });
            // 通知连接状态变化
            this.notifyConnectionStatusChange();
            
            // 自动重连（非用户主动断开且未超过最大重连次数）
            if (event.code !== 1000 && this.reconnectAttempts < this.maxReconnectAttempts) {
              this.scheduleReconnect();
            } else {
              this.reconnectAttempts = 0;
            }
            this.socket = null;
          });

          // 连接错误处理
          this.socket.onError((err) => {
            this.connected = false;
            this.authenticated = false;
            console.error(`❌ WebSocket错误 (${new Date().toLocaleTimeString()})`, err);
            // 构建可序列化的错误对象
            const serializableError = {
              message: err.message || String(err),
              code: err.code || 'unknown',
              stack: err.stack || ''
            };
            this.emit('connection_error', serializableError);
            reject(new Error(serializableError.message));
          });
        }
      });

    } catch (error) {
      console.error('WebSocket连接失败:', error);
      // 构建可序列化的错误对象
      const serializableError = {
        message: error.message || String(error),
        code: error.code || 'unknown',
        stack: error.stack || ''
      };
      this.emit('connection_error', serializableError);
      throw new Error(serializableError.message);
    }
  }

  /**
   * 处理接收到的WebSocket消息
   * @param {any} data - 接收到的原始消息数据
   */
  async handleMessage(data) { // 修正1：添加async关键字，支持内部await调用
    console.log("[收到消息] 类型:", typeof data, "内容:", data);
    try {
      // 过滤空消息
      if (data === null || data === undefined) {
        console.warn("收到空消息，忽略处理");
        return;
      }
      
      // 解析消息数据
      let message;
      if (typeof data === 'object' && !(data instanceof String)) {
        // 已经是对象类型（非字符串对象）
        message = data;
        console.log("[消息处理] 数据已是对象，直接使用");
      } else if (typeof data === 'string') {
        // 字符串类型尝试解析为JSON
        console.log("[消息处理] 字符串数据，尝试解析JSON");
        message = JSON.parse(data);
      } else {
        // 无法识别的类型
        console.warn("收到无法识别的消息类型，忽略处理");
        return;
      }
      
      // 生成带毫秒的时间戳
      const now = new Date();
      const timestamp = now.toLocaleTimeString() + '.' + now.getMilliseconds().toString().padStart(3, '0');
      
      // 处理认证失败消息
      if (message.type === 'auth_error') {
        this.authenticated = false;
        console.error(`❌ 认证失败 (${timestamp})`, message);
        this.emit('auth_error', message);
        
        // 如果认证失败原因是token过期，尝试刷新token并重连
        // 支持多种token过期错误消息格式
        const isTokenExpired = message.message && (
          message.message.includes('token expired') ||
          message.message.includes('Token expired') ||
          message.message.includes('Signature has expired') ||
          message.code === 401 ||
          message.code === 'TOKEN_EXPIRED'
        );
        
        if (isTokenExpired) {
          console.log('🔄 检测到token过期，尝试刷新token...');
          const refreshed = await this.refreshToken(); // 修正2：此处需await，需函数为async
          if (refreshed) {
            console.log('✅ Token刷新成功，尝试重新连接WebSocket');
            // 重置重连尝试次数
            this.reconnectAttempts = 0;
            // 重新连接
            setTimeout(() => {
              this.connect();
            }, 1000);
            return;
          }
        }
        
        // 认证失败且无法刷新token，不再重连
        this.reconnectAttempts = this.maxReconnectAttempts;
        // 触发连接关闭事件
        this.emit('connection_status_changed', { connected: false, reason: message.message });
        // 关闭连接
        setTimeout(() => {
          this.disconnect();
        }, 1000);
        return;
      }
      
      // 处理认证成功消息
      if (message.type === 'auth_success' || (message.status && message.status === 'success')) {
        this.authenticated = true;
        console.log(`✅ 认证成功 (${timestamp})`);
        this.emit('authenticated', message);
        
        // 认证成功后自动订阅已保存的设备
        if (this.deviceSubscriptions.size > 0) {
          console.log('自动订阅已存储的设备:', Array.from(this.deviceSubscriptions));
          this.resubscribe();
        }
        return;
      }
      // 处理设备更新消息（支持多种格式）- 修正3：修复拼写错误 message.typye → message.type
      if (message.type === 'sensor_data' || message.type === 'screen_state' || 
          message.type === 'light_state' || message.type === 'device_offline'||
          message.type === 'heartbeat' || message.type === 'device_online' ) {
        let deviceSN, updateType;
        
        // 处理新格式消息
        if (message.data?.sn && message.type) {
          deviceSN = message.data.sn;
          updateType = message.type;
        } else {
          // 处理旧格式消息
          deviceSN = message.device_sn;
          updateType = message.update_type;
        }
        
        console.log(`📱 收到设备更新 (${timestamp}) - 设备SN: ${deviceSN}, 类型: ${updateType}`);
        
        // 统一分发到标准事件名
        this.emit('device_update', message);
        
        // 向后兼容旧事件名
        if (deviceSN && updateType) {
          this.emit('user_device_update', message);
        }
        
        // 分发到特定设备的事件
        if (deviceSN) {
          this.emit(`device_update_${deviceSN}`, message);
          this.emit(`user_device_update_${deviceSN}`, message);
        }
        return;
      }
      
      // 处理订阅确认消息
      if (message.type === 'subscribed') {
        console.log(`✅ 订阅成功 (${timestamp})`, message);
        this.emit('subscribed', message);
        return;
      }
      
      // 其他类型消息，使用消息中的event或type作为事件名
      const eventName = message.event || message.type || 'message';
      this.emit(eventName, message);
    } catch (error) {
      console.error('WebSocket消息解析错误:', error);
      this.emit('message_error', { data, error });
    }
  }

  /**
   * 发送消息或触发本地事件
   * @param {string} event - 事件名称
   * @param {any} data - 要发送的数据
   */
  emit(event, data) {
    // 处理内部事件（不发送到服务器，仅触发本地回调）
    if (event.startsWith('connection_') || event === 'authenticated' || 
        event === 'error' || event === 'message_error') {
      const handlers = this.eventHandlers.get(event);
      if (handlers) {
        handlers.forEach(handler => {
          try {
            handler(data);
          } catch (err) {
            console.error('WebSocket事件处理器错误:', err);
          }
        });
      }
      return;
    }
    
    // 如果未连接，将消息加入队列
    if (!this.socket || !this.connected) {
      console.warn('WebSocket未连接，将消息添加到队列:', event);
      this.messageQueue.push({ event, data });
      return;
    }

    // 触发本地注册的事件处理器
    const handlers = this.eventHandlers.get(event);
    if (handlers) {
      handlers.forEach(handler => {
        try {
          handler(data);
        } catch (error) {
          console.error('WebSocket事件处理器错误:', error);
        }
      });
    }

    // 准备发送到服务器的消息格式
    const message = {
      event: event,
      data: data,
      timestamp: Date.now()
    };

    const messageStr = JSON.stringify(message);
    
    // 根据环境发送消息
    if (this.isH5 && this.socket && this.socket.readyState === WebSocket.OPEN) {
      this.socket.send(messageStr);
    } else if (!this.isH5 && this.socket) {
      this.socket.send({
        data: messageStr,
        fail: (err) => console.error(`❌ 消息发送失败 [${event}]:`, JSON.stringify(err))
      });
    }
  }

  /**
   * 注册事件监听器
   * @param {string} event - 事件名称
   * @param {Function} callback - 事件触发时的回调函数
   */
  on(event, callback) {
    if (!this.eventHandlers.has(event)) {
      this.eventHandlers.set(event, new Set());
    }
    this.eventHandlers.get(event).add(callback);
  }

  /**
   * 移除事件监听器
   * @param {string} event - 事件名称
   * @param {Function} callback - 要移除的回调函数
   */
  off(event, callback) {
    const handlers = this.eventHandlers.get(event);
    if (handlers) {
      handlers.delete(callback);
      // 如果事件没有监听器了，移除该事件
      if (handlers.size === 0) {
        this.eventHandlers.delete(event);
      }
    }
  }

  /**
   * 订阅指定设备
   * @param {string} deviceSN - 设备序列号
   */
  subscribeDevice(deviceSN) {
    if (!deviceSN) {
      console.warn('设备SN不能为空');
      return;
    }
    
    // 先添加到订阅列表，确保状态一致
    this.deviceSubscriptions.add(deviceSN);
    
    // 如果未连接，等待连接后自动订阅
    if (!this.socket || !this.connected) {
      console.warn('WebSocket未连接，已保存订阅信息，连接后自动订阅');
      return;
    }

    console.log('📱 订阅设备:', deviceSN);
    this.emit('subscribe_device', { device_sn: deviceSN });
  }

  /**
   * 取消订阅指定设备
   * @param {string} deviceSN - 设备序列号
   */
  unsubscribeDevice(deviceSN) {
    if (!deviceSN) return;
    
    // 从订阅列表中移除
    this.deviceSubscriptions.delete(deviceSN);
    
    // 如果未连接，无需发送取消订阅消息
    if (!this.socket || !this.connected) return;

    this.emit('unsubscribe_device', { device_sn: deviceSN });
  }

  /**
   * 订阅当前用户的所有设备
   */
  subscribeUserDevices() {
    if (!this.socket || !this.connected) {
      console.warn('WebSocket未连接，无法订阅用户设备');
      return;
    }

    this.emit('subscribe_user_devices');
  }

  /**
   * 断开WebSocket连接
   */
  disconnect() {
    // 停止心跳检测
    this.stopHeartbeat();
    
    // 清除重连定时器
    if (this.reconnectTimer) {
      clearTimeout(this.reconnectTimer);
      this.reconnectTimer = null;
    }
    
    // 关闭连接
    if (this.socket) {
      if (this.isH5) {
        this.socket.close(1000, "用户主动断开");
      } else {
        this.socket.close({
          code: 1000,
          reason: "用户主动断开",
          success: () => console.log("🔌 主动断开连接")
        });
      }
      this.socket = null;
    }
    
    // 更新状态
    this.connected = false;
    this.authenticated = false;
    this.reconnectAttempts = 0;
  }

  /**
   * 清空消息队列，发送所有暂存的消息
   */
  flushMessageQueue() {
    while (this.messageQueue.length > 0) {
      const { event, data } = this.messageQueue.shift();
      console.log(`📤 发送队列中的消息: ${event}`);
      this.emit(event, data);
    }
  }

  /**
   * 安排重连操作（使用指数退避策略）
   */
  scheduleReconnect() {
    // 停止当前心跳
    this.stopHeartbeat();
    
    // 先检查是否有有效token
    this.ensureValidToken().then(token => {
      if (!token) {
        console.error('❌ 没有有效的Token，停止重连');
        this.emit('auth_required', { message: '没有有效的认证Token' });
        this.reconnectAttempts = 0;
        return;
      }
      
      // 如果未超过最大重连次数
      if (this.reconnectAttempts < this.maxReconnectAttempts) {
        this.reconnectAttempts++;
        // 指数退避：每次重连延迟时间 = 基础延迟 * 1.5^(尝试次数-1)
        const delay = this.reconnectDelay * Math.pow(1.5, this.reconnectAttempts - 1);
        console.log(`⏱️ WebSocket ${Math.round(delay/1000)}秒后重连 (尝试 ${this.reconnectAttempts}/${this.maxReconnectAttempts})`);
        
        this.reconnectTimer = setTimeout(() => {
          // 尝试重连，如果失败继续安排重连
          this.connect().catch(() => {
            this.scheduleReconnect();
          });
        }, delay);
      } else {
        // 达到最大重连次数
        console.error('❌ WebSocket重连失败，已达到最大重连次数');
        this.emit('reconnect_failed', { attempts: this.maxReconnectAttempts });
      }
    }).catch(err => {
      console.error('检查token有效性失败:', err);
      this.emit('auth_required', { message: 'Token验证失败' });
      this.reconnectAttempts = 0;
    });
    
    // 【修正4】删除重复的重连逻辑（原代码此处重复执行了重连判断，导致重连次数异常）
  }

  /**
   * 重新订阅所有已保存的设备
   */
  resubscribe() {
    this.deviceSubscriptions.forEach(deviceSN => {
      this.subscribeDevice(deviceSN);
    });
  }

  /**
   * 启动心跳检测
   */
  startHeartbeat() {
    // 清除已有定时器
    if (this.heartbeatTimer) {
      clearInterval(this.heartbeatTimer);
    }
    
    // 定时发送心跳消息
    this.heartbeatTimer = setInterval(() => {
      if (this.connected) {
        this.emit('ping', { timestamp: Date.now() });
      }
    }, this.heartbeatInterval);
  }

  /**
   * 停止心跳检测
   */
  stopHeartbeat() {
    if (this.heartbeatTimer) {
      clearInterval(this.heartbeatTimer);
      this.heartbeatTimer = null;
    }
  }

  /**
   * 获取当前连接状态信息
   * @returns {Object} 包含连接状态、认证状态、重连次数和订阅列表的对象
   */
  getConnectionState() {
    return {
      connected: this.connected,
      authenticated: this.authenticated,
      reconnectAttempts: this.reconnectAttempts,
      subscriptions: Array.from(this.deviceSubscriptions)
    };
  }

  /**
   * 检查是否已连接并认证
   * @returns {boolean} 连接且认证成功返回true，否则返回false
   */
  isConnected() {
    return this.connected && this.authenticated;
  }

  /**
   * 检查是否已认证
   * @returns {boolean} 认证成功返回true，否则返回false
   */
  isAuthenticated() {
    return this.authenticated;
  }
  
  /**
   * 确保token有效，如果无效则尝试刷新
   * @returns {Promise<string|null>} 有效的token或null
   */
  async ensureValidToken() {
    // 尝试获取认证token（优先从token键获取）
    let token = getToken();
    console.log('🔑 从token键获取的token:', token ? '已获取' : '未获取');
    
    // 如果token不存在，尝试从用户信息中获取
    if (!token) {
      console.log('🔄 尝试从userInfo获取token...');
      const userInfo = getUserInfo();
      console.log('👤 getUserInfo返回类型:', typeof userInfo);
      token = userInfo?.token || null;
      console.log('🔑 从userInfo获取的token:', token ? '已获取' : '未获取');
    }
    
    // 如果存在token，尝试检查其是否接近过期或已过期
    if (token) {
      try {
        // 简单检查token是否包含过期信息
        const tokenParts = token.split('.');
        if (tokenParts.length >= 2) {
          try {
            // 尝试解码JWT的payload部分（处理URL安全Base64）
            const payload = JSON.parse(atob(tokenParts[1].replace(/-/g, '+').replace(/_/g, '/')));
            // 检查token是否将在5分钟内过期
            if (payload.exp && Date.now() >= payload.exp * 1000 - 5 * 60 * 1000) {
              console.log('🔄 token将在5分钟内过期，尝试刷新...');
              const refreshed = await this.refreshToken();
              if (refreshed) {
                return getToken(); // 刷新成功后返回新token
              }
            }
          } catch (e) {
            console.warn('解析token payload失败，跳过过期检查:', e);
          }
        }
      } catch (e) {
        console.error('检查token有效性时出错:', e);
      }
    }
    
    return token;
  }
  
  /**
   * 刷新token
   * @returns {Promise<boolean>} 刷新成功返回true，否则返回false
   */
  async refreshToken() {
    try {
      console.log('🔄 正在刷新token...');
      const userInfo = getUserInfo();
      const refreshToken = userInfo?.refreshToken;
      
      if (!refreshToken) {
        console.error('❌ 没有refreshToken，无法刷新');
        return false;
      }
      
      // 发送刷新token请求到服务器
      const response = await request('/api/auth/refresh', {
        method: 'POST',
        data: {
          refreshToken: refreshToken
        }
      });
      
      // 适配后端API的多种响应格式（有些返回code=200，有些返回success=true）
      const isSuccess = response.success || (response.code && response.code === 200);
      
      if (isSuccess && response.data && response.data.token) {
        // 保存新token和用户信息
        setToken(response.data.token);
        
        // 更新用户信息中的token
        const updatedUserInfo = {
          ...userInfo,
          token: response.data.token,
          refreshToken: response.data.refreshToken || userInfo.refreshToken // 保留或更新refreshToken
        };
        setUserInfo(updatedUserInfo);
        
        console.log('✅ Token刷新成功');
        this.emit('token_refreshed', { newToken: response.data.token });
        return true;
      } else {
        console.error('❌ Token刷新失败:', response.message || response.data?.message || '未知错误');
        return false;
      }
    } catch (error) {
      console.error('❌ Token刷新请求失败:', error);
      return false;
    }
  }

  /**
   * 获取连接状态的文本描述
   * @returns {string} 连接状态描述
   */
  getConnectionStatus() {
    if (!this.socket) return '未创建';
    
    // H5环境可以直接获取WebSocket状态
    if (this.isH5 && this.socket) {
      switch (this.socket.readyState) {
        case WebSocket.CONNECTING: return '连接中';
        case WebSocket.OPEN: return '已连接';
        case WebSocket.CLOSING: return '关闭中';
        case WebSocket.CLOSED: return '已关闭';
        default: return '未知';
      }
    } else {
      // 小程序/APP环境根据内部状态判断
      if (this.connected) return '已连接';
      if (this.reconnectAttempts > 0) return `重连中(${this.reconnectAttempts})`;
      return '未连接';
    }
  }
  
  /**
   * 检查WebSocket是否已连接
   * @returns {boolean} 连接状态
   */
  isConnected() {
    if (this.isH5 && this.socket) {
      return this.socket.readyState === WebSocket.OPEN;
    }
    return this.connected;
  }
  
  /**
   * 监听连接状态变化
   * @param {Function} callback - 状态变化时的回调函数
   */
  onConnectionStatusChange(callback) {
    if (typeof callback !== 'function') return;
    
    // 初始化连接状态监听器集合
    if (!this.connectionStatusHandlers) {
      this.connectionStatusHandlers = new Set();
    }
    
    // 添加回调到监听器集合
    this.connectionStatusHandlers.add(callback);
    
    // 立即调用一次回调，传递当前状态
    callback(this.isConnected());
    
    // 返回移除监听器的函数
    return () => {
      this.connectionStatusHandlers.delete(callback);
    };
  }
  
  /**
   * 通知所有连接状态监听器
   * @private
   */
  notifyConnectionStatusChange() {
    if (!this.connectionStatusHandlers) return;
    
    const status = this.isConnected();
    this.connectionStatusHandlers.forEach(callback => {
      try {
        callback(status);
      } catch (error) {
        console.error('通知连接状态变化时出错:', error);
      }
    });
  }
}

// 创建单例实例
const websocketService = new WebSocketService();

export default websocketService;
export { WebSocketService };