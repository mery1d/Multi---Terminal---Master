// 简化版Socket.IO客户端库，适配uni-app
class EventEmitter {
  constructor() {
    this.events = {}
  }

  on(event, callback) {
    if (!this.events[event]) {
      this.events[event] = []
    }
    this.events[event].push(callback)
  }

  off(event, callback) {
    if (this.events[event]) {
      this.events[event] = this.events[event].filter(cb => cb !== callback)
    }
  }

  emit(event, ...args) {
    if (this.events[event]) {
      this.events[event].forEach(callback => callback(...args))
    }
  }
}

class SocketIOClient extends EventEmitter {
  constructor(url, options = {}) {
    super()
    this.url = url
    this.options = options
    this.connected = false
    this.socket = null
    this.reconnectTimer = null
    this.reconnectAttempts = 0
    this.maxReconnectAttempts = 5
  }

  connect() {
    if (this.socket && this.socket.readyState === 1) {
      return
    }

    const wsUrl = this.url.replace(/^http/, 'ws') + '/socket.io/?EIO=4&transport=websocket'
    
    try {
      this.socket = uni.connectSocket({
        url: wsUrl,
        header: this.options.auth ? {
          'Authorization': `Bearer ${this.options.auth.token}`
        } : {}
      })

      this.socket.onOpen(() => {
        this.connected = true
        this.reconnectAttempts = 0
        this.emit('connect')
      })

      this.socket.onMessage((res) => {
        try {
          const data = JSON.parse(res.data)
          if (data.type === 'event') {
            this.emit(data.event, data.data)
          }
        } catch (e) {
          // 处理二进制数据或其他格式
        }
      })

      this.socket.onClose(() => {
        this.connected = false
        this.emit('disconnect')
        this.attemptReconnect()
      })

      this.socket.onError((error) => {
        this.emit('connect_error', error)
      })

    } catch (error) {
      this.emit('connect_error', error)
    }
  }

  disconnect() {
    if (this.socket) {
      this.socket.close()
      this.connected = false
      if (this.reconnectTimer) {
        clearTimeout(this.reconnectTimer)
      }
    }
  }

  emit(event, data) {
    if (this.socket && this.connected) {
      this.socket.send({
        data: JSON.stringify({
          type: 'event',
          event: event,
          data: data
        })
      })
    }
  }

  attemptReconnect() {
    if (this.reconnectAttempts < this.maxReconnectAttempts) {
      this.reconnectAttempts++
      const delay = Math.min(1000 * Math.pow(2, this.reconnectAttempts), 30000)
      
      this.reconnectTimer = setTimeout(() => {
        this.connect()
      }, delay)
    }
  }
}

// 创建Socket.IO实例的函数
function io(url, options) {
  return new SocketIOClient(url, options)
}

export default io
export { SocketIOClient }