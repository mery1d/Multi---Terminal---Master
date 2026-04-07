<template>
  <view class="container">
    <h1 class="title">🔌 WebSocket连接测试</h1>

    <!-- Token 输入 -->
    <view class="user-input">
      <label for="token">JWT Token:</label>
      <input
        v-model="token"
        id="token"
        placeholder="输入JWT Token进行测试"
        maxlength="1000"
      />
    </view>

    <!-- 按钮 -->
    <view class="btn-group">
      <button class="connect-btn" @click="connectWebSocket">🔗 建立连接</button>
      <button class="disconnect-btn" @click="disconnectWebSocket">❌ 断开连接</button>
      <button class="latency-btn" @click="testLatency">⚡ 测试延迟</button>
    </view>

    <!-- 连接状态 -->
    <div :class="['status', connectionClass]">
      {{ connectionText }}
    </div>

    <!-- 消息日志 -->
    <div class="messages">
      <h4>📋 消息日志</h4>
      <div class="message-log">
        <div
          v-for="(msg, index) in messageLog"
          :key="index"
          class="message"
          :class="msg.type"
          v-html="msg.html"
        ></div>
      </div>
    </div>
  </view>
</template>

<script setup>
import { ref, computed, onUnmounted, onMounted } from "vue"
import { getWsSecureUrl } from '@/config/server.js'

let ws = null
const isH5 = typeof WebSocket !== "undefined"

// 状态管理
const token = ref("")
const status = ref("disconnected") // "disconnected" | "connected" | "connecting"
const messageLog = ref([])
const reconnectAttempts = ref(0)
const maxReconnectAttempts = 5
const reconnectDelay = 3000 // 3秒重连间隔

// 添加日志（支持HTML格式，新消息放最前面）
function addMessage(html, type = "info") {
  console.log("[日志]", html)
  messageLog.value.unshift({
    html,
    type,
    time: new Date().toLocaleTimeString(),
  })
}

// 连接WebSocket
function connectWebSocket() {
  if (!token.value) {
    alert("请输入 JWT Token！")
    return
  }

  if (ws && (isH5 ? ws.readyState === WebSocket.OPEN : true)) {
    addMessage('已经连接，无需重复连接', "warning")
    return
  }

  status.value = "connecting"
  const socketUrl = getWsSecureUrl() || 'ws://192.168.1.10:5001'
  addMessage(`正在连接到 ${socketUrl} 使用Token`)

  if (isH5) {
    try {
      ws = new WebSocket(socketUrl)

      ws.onopen = () => {
        status.value = "connected"
        reconnectAttempts.value = 0 // 重置重连计数
        const connectTime = new Date().toLocaleTimeString()
        addMessage(`🔌 WebSocket连接成功！ (${connectTime})`, "success")

        const authMessage = { token: token.value }
        ws.send(JSON.stringify(authMessage))
        addMessage(`➡️ Token已发送 (${new Date().toLocaleTimeString()})`)
      }

      ws.onmessage = (event) => handleMessage(event.data)

      ws.onclose = (event) => {
        status.value = "disconnected"
        const closeTime = new Date().toLocaleTimeString()
        addMessage(`❌ 连接已关闭 (${closeTime})<br>代码: ${event.code}, 原因: ${event.reason || '无'}`, "error")
        
        // 自动重连（非用户主动断开）
        if (event.code !== 1000 && reconnectAttempts.value < maxReconnectAttempts) {
          setTimeout(() => {
            reconnectAttempts.value++
            addMessage(`🔄 尝试第${reconnectAttempts.value}次重连...`, "warning")
            connectWebSocket()
          }, reconnectDelay)
        } else {
          reconnectAttempts.value = 0
        }
        ws = null
      }

      ws.onerror = (error) => {
        status.value = "disconnected"
        const errorTime = new Date().toLocaleTimeString()
        addMessage(`❌ WebSocket错误 (${errorTime})`, "error")
      }
    } catch (err) {
      status.value = "disconnected"
      addMessage("连接失败: " + err.message, "error")
    }
  } else {
    // App/小程序
    ws = uni.connectSocket({
      url: socketUrl,
      success: () => console.log("✅ uni.connectSocket 调用成功"),
      fail: (err) => console.error("❌ uni.connectSocket 调用失败", err),
    })

    ws.onOpen(() => {
      status.value = "connected"
      reconnectAttempts.value = 0 // 重置重连计数
      const connectTime = new Date().toLocaleTimeString()
      addMessage(`🔌 App/小程序 WebSocket连接成功！ (${connectTime})`, "success")

      const authMessage = { token: token.value }
      ws.send({
        data: JSON.stringify(authMessage),
        success: () => addMessage(`➡️ Token已发送 (${new Date().toLocaleTimeString()})`),
        fail: (err) => addMessage("❌ 认证消息发送失败: " + JSON.stringify(err), "error"),
      })
    })

    ws.onMessage((res) => handleMessage(res.data))

    ws.onClose((event) => {
      status.value = "disconnected"
      const closeTime = new Date().toLocaleTimeString()
      addMessage(`❌ 连接已关闭 (${closeTime})<br>代码: ${event.code}, 原因: ${event.reason || '无'}`, "error")
      
      // 自动重连（非用户主动断开）
      if (event.code !== 1000 && reconnectAttempts.value < maxReconnectAttempts) {
        setTimeout(() => {
          reconnectAttempts.value++
          addMessage(`🔄 尝试第${reconnectAttempts.value}次重连...`, "warning")
          connectWebSocket()
        }, reconnectDelay)
      } else {
        reconnectAttempts.value = 0
      }
      ws = null
    })

    ws.onError((err) => {
      status.value = "disconnected"
      const errorTime = new Date().toLocaleTimeString()
      addMessage(`❌ WebSocket错误 (${errorTime})`, "error")
    })
  }
}

// 处理接收到的消息
function handleMessage(data) {
  console.log("[收到消息]", data)
  try {
    const message = JSON.parse(data)
    const now = new Date()
    const timestamp = now.toLocaleTimeString() + '.' + now.getMilliseconds().toString().padStart(3, '0')
    
    let displayHtml = `<strong>⏰ ${timestamp}</strong><br>`
    let delayInfo = ''
    let serverTimestamp = null
    
    // 检查各种可能的时间戳字段
    if (message.ts && typeof message.ts === 'number') {
      serverTimestamp = message.ts
    } else if (message.timestamp && typeof message.timestamp === 'number') {
      serverTimestamp = message.timestamp
    } else if (message.d && message.d.ts) {
      serverTimestamp = message.d.ts
    }
    
    // 如果找到服务器时间戳，计算延迟
    if (serverTimestamp !== null) {
      const delay = Date.now() - serverTimestamp
      delayInfo = `<br>⚡ 延迟: ${delay}ms`
    }
    
    if (message.type === 'data') {
      displayHtml += `📊 数据推送: ${JSON.stringify(message.d)}${delayInfo}`
    } else if (message.t === 'data') {
      displayHtml += `📊 数据推送: ${JSON.stringify(message.d)}${delayInfo}`
    } else if (message.t === 'test') {
      displayHtml += `🧪 测试消息: ${JSON.stringify(message.d)}${delayInfo}`
    } else if (message.type === 'pong' || message.type === 'ping') {
      displayHtml += `🏓 ${message.type === 'pong' ? 'Pong' : 'Ping'}消息${delayInfo}`
    } else if (message.device_sn) {
      displayHtml += `📱 设备消息: ${JSON.stringify(message)}${delayInfo}`
    } else {
      displayHtml += `📋 ${JSON.stringify(message)}${delayInfo}`
    }
    
    addMessage(displayHtml, 'success')
  } catch {
    addMessage(`📄 原始消息: ${data}`, "info")
  }
}

// 断开连接
function disconnectWebSocket() {
  if (!ws) {
    addMessage("⚠️ 没有活动的连接", "warning")
    return
  }

  if (isH5) {
    ws.close(1000, "用户主动断开")
    reconnectAttempts.value = 0 // 重置重连计数
    addMessage("🔌 主动断开连接", "info")
    ws = null
  } else {
    ws.close({
      code: 1000,
      reason: "用户主动断开",
      success: () => {
        addMessage("🔌 主动断开连接", "info")
        reconnectAttempts.value = 0 // 重置重连计数
      },
      fail: (err) => addMessage("❌ 断开失败: " + JSON.stringify(err), "error"),
    })
    ws = null
  }
}

// 测试延迟
function testLatency() {
  if (!ws || (isH5 && ws.readyState !== WebSocket.OPEN)) {
    alert('请先建立WebSocket连接！')
    return
  }

  const testData = {
    type: 'ping_test',
    timestamp: Date.now(),
    data: '延迟测试数据'
  }

  console.log('🚀 开始延迟测试...')
  addMessage('🚀 开始延迟测试...', 'info')

  // 发送测试消息
  const startTime = Date.now()
  
  if (isH5) {
    ws.send(JSON.stringify(testData))
  } else {
    ws.send({
      data: JSON.stringify(testData),
      fail: (err) => addMessage(`❌ 测试消息发送失败: ${JSON.stringify(err)}`, 'error')
    })
  }
  
  addMessage(`📤 测试消息已发送 (${new Date().toLocaleTimeString()})`, 'info')
}

// 计算属性
const connectionText = computed(() => {
  switch (status.value) {
    case "connected":
      return "✅ 已连接"
    case "connecting":
      return "⏳ 正在连接..."
    default:
      return "❌ 未连接"
  }
})
const connectionClass = computed(() => status.value)

// 定期状态检查
onMounted(() => {
  addMessage('📢 测试页面已加载，请输入 Token 并点击"建立连接"')
  
  // 每10秒检查一次连接状态
  setInterval(() => {
    if (ws) {
      console.log('📊 WebSocket状态:', {
        readyState: getConnectionStatus(),
        url: isH5 ? ws.url : 'uni-app WebSocket'
      });
    }
  }, 10000);
})

// 页面卸载时关闭连接
onUnmounted(() => {
  if (ws) {
    if (isH5) {
      ws.close();
    } else {
      ws.close({});
    }
    ws = null;
    console.log("[卸载] 关闭WebSocket连接")
  }
})

// 获取连接状态文本
function getConnectionStatus() {
  if (!ws) return '未创建';
  if (isH5) {
    switch (ws.readyState) {
      case WebSocket.CONNECTING: return '连接中';
      case WebSocket.OPEN: return '已连接';
      case WebSocket.CLOSING: return '关闭中';
      case WebSocket.CLOSED: return '已关闭';
      default: return '未知';
    }
  } else {
    // 小程序/APP 无法直接获取状态，返回当前状态管理值
    return status.value;
  }
}
</script>

<style scoped>
.container {
  font-family: "Microsoft YaHei", Arial, sans-serif;
  max-width: 600px;
  margin: 50px auto;
  padding: 20px;
  background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
  min-height: 100vh;
  border-radius: 15px;
}
.title {
  text-align: center;
  color: #333;
  margin-bottom: 30px;
  font-size: 26px;
}
.user-input {
  margin: 20px 0;
}
.user-input label {
  display: block;
  margin-bottom: 5px;
  font-weight: bold;
}
.user-input input {
  width: 100%;
  padding: 12px;
  border: 2px solid #ddd;
  border-radius: 8px;
  font-size: 16px;
}
.btn-group {
  text-align: center;
  margin: 20px 0;
}
button {
  padding: 12px 30px;
  margin: 10px;
  border: none;
  border-radius: 25px;
  cursor: pointer;
  font-size: 16px;
  transition: all 0.3s ease;
}
.connect-btn {
  background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
  color: white;
}
.connect-btn:hover {
  transform: translateY(-2px);
  box-shadow: 0 5px 15px rgba(0, 0, 0, 0.2);
}
.disconnect-btn {
  background: linear-gradient(135deg, #ff6b6b 0%, #ffa726 100%);
  color: white;
}
.disconnect-btn:hover {
  transform: translateY(-2px);
  box-shadow: 0 5px 15px rgba(0, 0, 0, 0.2);
}
.latency-btn {
  background: linear-gradient(135deg, #36d1dc 0%, #5b86e5 100%);
  color: white;
}
.latency-btn:hover {
  transform: translateY(-2px);
  box-shadow: 0 5px 15px rgba(0, 0, 0, 0.2);
}
.status {
  padding: 15px;
  border-radius: 10px;
  margin: 15px 0;
  font-weight: bold;
  text-align: center;
  font-size: 18px;
}
.connected {
  background: linear-gradient(135deg, #84fab0 0%, #8fd3f4 100%);
  color: #155724;
}
.disconnected {
  background: linear-gradient(135deg, #ffecd2 0%, #fcb69f 100%);
  color: #721c24;
}
.connecting {
  background: linear-gradient(135deg, #a8edea 0%, #fed6e3 100%);
  color: #856404;
}
.messages {
  max-height: 500px; /* 加大日志框 */
  overflow-y: auto;
  border: 1px solid #ddd;
  padding: 15px;
  background: white;
  border-radius: 10px;
  margin-top: 20px;
}
.message {
  margin: 8px 0;
  padding: 10px;
  border-radius: 8px;
  background: #e3f2fd;
  border-left: 4px solid #2196f3;
}
.message.error {
  background: #ffebee;
  border-left-color: #f44336;
}
.message.success {
  background: #e8f5e8;
  border-left-color: #4caf50;
}
.message.warning {
  background: #fff3cd;
  border-left-color: #ff9800;
}
</style>