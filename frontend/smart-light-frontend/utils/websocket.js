// utils/websocket.js - 原生WebSocket实现（与测试代码native_websocket_test.vue保持一致）
import { getWsSecureUrl } from '@/config/server.js'

class WebSocketService {
  constructor() {
    this.socket = null
    this.connected = false
    this.authenticated = false
    this.reconnectTimer = null
    this.reconnectAttempts = 0
    this.maxReconnectAttempts = 5
    this.reconnectDelay = 3000
    this.deviceSubscriptions = new Set()
    this.userSubscriptions = new Set()
    this.messageHandlers = new Map()
    this.heartbeatTimer = null
    this.heartbeatInterval = 30000 // 30秒心跳
    this.token = null
    this.isH5 = typeof WebSocket !== "undefined"
  }

  // 建立原生WebSocket连接
  async connect() {
    if (this.connected && this.authenticated) {
      return Promise.resolve()
    }

    const userInfo = uni.getStorageSync('userInfo')
    if (!userInfo || !userInfo.token) {
      throw new Error('用户未登录')
    }
    
    this.token = userInfo.token
    
    // 从配置中获取WebSocket URL，默认使用测试代码中的地址
    const socketUrl = getWsSecureUrl() || 'ws://192.168.1.10:5001'
    
    console.log(`正在连接到 ${socketUrl}`)
    
    return new Promise((resolve, reject) => {
      if (this.isH5) {
        try {
          this.socket = new WebSocket(socketUrl)

          this.socket.onopen = () => {
            this.connected = true
            this.reconnectAttempts = 0 // 重置重连计数
            console.log(`🔌 WebSocket连接成功！ (${new Date().toLocaleTimeString()})`)
            this.startHeartbeat()
            
            // 发送认证信息
            const authMessage = { token: this.token }
            this.socket.send(JSON.stringify(authMessage))
            console.log(`➡️ Token已发送 (${new Date().toLocaleTimeString()})`)
            resolve()
          }

          this.socket.onmessage = (event) => this.handleMessage(event.data)

          this.socket.onclose = (event) => {
            this.connected = false
            this.authenticated = false
            console.log(`❌ 连接已关闭 (${new Date().toLocaleTimeString()})\n代码: ${event.code}, 原因: ${event.reason || '无'}`)
            
            // 自动重连（非用户主动断开）
            if (event.code !== 1000 && this.reconnectAttempts < this.maxReconnectAttempts) {
              this.scheduleReconnect()
            } else {
              this.reconnectAttempts = 0
            }
            this.socket = null
          }

          this.socket.onerror = (error) => {
            this.connected = false
            this.authenticated = false
            console.error(`❌ WebSocket错误 (${new Date().toLocaleTimeString()})`, error)
            reject(error)
          }
        } catch (err) {
          this.connected = false
          console.error("连接失败: ", err.message)
          reject(err)
        }
      } else {
        // App/小程序环境
        this.socket = uni.connectSocket({
          url: socketUrl,
          success: () => console.log("✅ uni.connectSocket 调用成功"),
          fail: (err) => {
            console.error("❌ uni.connectSocket 调用失败", err)
            reject(err)
          },
        })

        this.socket.onOpen(() => {
          this.connected = true
          this.reconnectAttempts = 0 // 重置重连计数
          console.log(`🔌 App/小程序 WebSocket连接成功！ (${new Date().toLocaleTimeString()})`)
          this.startHeartbeat()

          // 发送认证信息
          const authMessage = { token: this.token }
          this.socket.send({
            data: JSON.stringify(authMessage),
            success: () => console.log(`➡️ Token已发送 (${new Date().toLocaleTimeString()})`),
            fail: (err) => console.error("❌ 认证消息发送失败: ", JSON.stringify(err))
          })
          resolve()
        })

        this.socket.onMessage((res) => this.handleMessage(res.data))

        this.socket.onClose((event) => {
          this.connected = false
          this.authenticated = false
          console.log(`❌ 连接已关闭 (${new Date().toLocaleTimeString()})\n代码: ${event.code}, 原因: ${event.reason || '无'}`)
          
          // 自动重连（非用户主动断开）
          if (event.code !== 1000 && this.reconnectAttempts < this.maxReconnectAttempts) {
            this.scheduleReconnect()
          } else {
            this.reconnectAttempts = 0
          }
          this.socket = null
        })

        this.socket.onError((err) => {
          this.connected = false
          this.authenticated = false
          console.error(`❌ WebSocket错误 (${new Date().toLocaleTimeString()})`, err)
          reject(err)
        })
      }
    })
  }

  // 处理接收到的消息
  handleMessage(data) {
    console.log("[收到消息]", data)
    try {
      const message = JSON.parse(data)
      const now = new Date()
      const timestamp = now.toLocaleTimeString() + '.' + now.getMilliseconds().toString().padStart(3, '0')
      
      // 检查是否为认证成功消息
      if (message.type === 'auth_success' || (message.status && message.status === 'success')) {
        this.authenticated = true
        console.log(`✅ 认证成功 (${timestamp})`)
        this.emit('authenticated', message)
        this.resubscribe() // 认证成功后重新订阅
        return
      }
      
      // 处理各种类型的消息
      if (message.type === 'data' || message.t === 'data') {
        const eventName = message.device_sn ? `device_update_${message.device_sn}` : 'device_update'
        this.emit(eventName, message)
      } else if (message.type === 'pong' || message.type === 'ping') {
        this.emit('heartbeat', message)
      } else if (message.device_sn) {
        // 设备特定消息
        const eventName = `device_update_${message.device_sn}`
        this.emit(eventName, message)
        this.emit('device_update', message)
      } else {
        // 其他消息
        const eventName = message.event || message.type || 'message'
        this.emit(eventName, message)
      }
    } catch (error) {
      console.error('WebSocket消息解析错误:', error)
      this.emit('message_error', { data, error })
    }
  }

  // 发送消息
  emit(event, data) {
    if (!this.connected) {
      console.warn('WebSocket未连接，消息发送失败:', event)
      return
    }

    const message = {
      event: event,
      data: data,
      timestamp: Date.now()
    }

    const messageStr = JSON.stringify(message)
    
    if (this.isH5 && this.socket && this.socket.readyState === WebSocket.OPEN) {
      this.socket.send(messageStr)
    } else if (!this.isH5 && this.socket) {
      this.socket.send({
        data: messageStr,
        fail: (err) => console.error(`❌ 消息发送失败 [${event}]:`, JSON.stringify(err))
      })
    }
  }

  // 启动心跳
  startHeartbeat() {
    if (this.heartbeatTimer) {
      clearInterval(this.heartbeatTimer)
    }
    
    this.heartbeatTimer = setInterval(() => {
      if (this.connected) {
        this.emit('ping', { timestamp: Date.now() })
      }
    }, this.heartbeatInterval)
  }

  // 停止心跳
  stopHeartbeat() {
    if (this.heartbeatTimer) {
      clearInterval(this.heartbeatTimer)
      this.heartbeatTimer = null
    }
  }

  // 断开连接
  disconnect() {
    this.stopHeartbeat()
    
    if (this.reconnectTimer) {
      clearTimeout(this.reconnectTimer)
      this.reconnectTimer = null
    }
    
    if (this.socket) {
      if (this.isH5) {
        this.socket.close(1000, "用户主动断开")
      } else {
        this.socket.close({
          code: 1000,
          reason: "用户主动断开",
          success: () => console.log("🔌 主动断开连接")
        })
      }
      this.socket = null
    }
    
    this.connected = false
    this.authenticated = false
    this.reconnectAttempts = 0 // 重置重连计数
  }

  // 重新连接
  scheduleReconnect() {
    this.stopHeartbeat()
    
    if (this.reconnectAttempts < this.maxReconnectAttempts) {
      this.reconnectAttempts++
      const delay = this.reconnectDelay * Math.pow(1.5, this.reconnectAttempts - 1) // 指数退避
      console.log(`WebSocket ${Math.round(delay/1000)}秒后重连 (尝试 ${this.reconnectAttempts}/${this.maxReconnectAttempts})`)
      
      this.reconnectTimer = setTimeout(() => {
        this.connect().catch(() => {
          this.scheduleReconnect()
        })
      }, delay)
    } else {
      console.error('WebSocket重连失败，已达到最大重连次数')
      // 触发重连失败事件
      this.emit('reconnect_failed', { attempts: this.maxReconnectAttempts })
    }
  }

  // 重新订阅
  resubscribe() {
    // 重新订阅设备
    this.deviceSubscriptions.forEach(deviceSn => {
      this.subscribeDevice(deviceSn)
    })

    // 重新订阅用户
    this.userSubscriptions.forEach(userId => {
      this.subscribeUser(userId)
    })
  }

  // 订阅设备更新
  subscribeDevice(deviceSn) {
    if (!deviceSn) return
    
    this.deviceSubscriptions.add(deviceSn)
    this.emit('subscribe_device', { device_sn: deviceSn })
    console.log('订阅设备:', deviceSn)
  }

  // 订阅用户更新
  subscribeUser(userId) {
    if (!userId) return
    
    this.userSubscriptions.add(userId)
    this.emit('subscribe_user', { user_id: userId })
    console.log('订阅用户:', userId)
  }

  // 取消订阅设备
  unsubscribeDevice(deviceSn) {
    this.deviceSubscriptions.delete(deviceSn)
    this.emit('unsubscribe_device', { device_sn: deviceSn })
  }

  // 取消订阅用户
  unsubscribeUser(userId) {
    this.userSubscriptions.delete(userId)
    this.emit('unsubscribe_user', { user_id: userId })
  }

  // 注册消息处理器（支持一次性监听）
  on(event, handler, once = false) {
    if (!this.messageHandlers.has(event)) {
      this.messageHandlers.set(event, [])
    }
    
    const wrappedHandler = once ? (...args) => {
      handler(...args)
      this.off(event, wrappedHandler)
    } : handler
    
    this.messageHandlers.get(event).push(wrappedHandler)
    return wrappedHandler // 返回包装后的处理器用于移除
  }

  // 注册一次性消息处理器
  once(event, handler) {
    return this.on(event, handler, true)
  }

  // 移除消息处理器
  off(event, handler) {
    if (this.messageHandlers.has(event)) {
      const handlers = this.messageHandlers.get(event)
      const index = handlers.indexOf(handler)
      if (index > -1) {
        handlers.splice(index, 1)
      }
      
      // 清理空数组
      if (handlers.length === 0) {
        this.messageHandlers.delete(event)
      }
    }
  }

  // 获取连接状态
  isConnected() {
    return this.connected && this.authenticated
  }

  // 获取连接信息
  getConnectionInfo() {
    return {
      connected: this.connected,
      authenticated: this.authenticated,
      deviceSubscriptions: Array.from(this.deviceSubscriptions),
      userSubscriptions: Array.from(this.userSubscriptions),
      reconnectAttempts: this.reconnectAttempts
    }
  }

  // 获取连接状态文本
  getConnectionStatus() {
    if (!this.socket) return '未创建';
    if (this.isH5 && this.socket) {
      switch (this.socket.readyState) {
        case WebSocket.CONNECTING: return '连接中';
        case WebSocket.OPEN: return '已连接';
        case WebSocket.CLOSING: return '关闭中';
        case WebSocket.CLOSED: return '已关闭';
        default: return '未知';
      }
    } else {
      // 小程序/APP 无法直接获取状态，返回当前状态管理值
      if (this.connected) return '已连接';
      if (this.reconnectAttempts > 0) return `重连中(${this.reconnectAttempts})`;
      return '未连接';
    }
  }
}

// 创建单例实例
const websocketService = new WebSocketService()

export default websocketService