<template>
  <view class="app-container">
    <scroll-view class="content-area" scroll-y>
      <!-- 设备状态卡片 -->
      <DeviceStatusCard 
        :device-name="deviceName"
        :online="online"
        :power-on="powerOn"
        :desk-light="deskLight"
        :scene-mode="getModeLabel"
        :socket-connected="socketConnected"
        @power-change="onPowerChange" />

      <!-- 亮度控制卡片 -->
      <BrightnessControlCard
        :online="online"
        :power-on="powerOn"
        :desk-light="deskLight"
        :screen-light="screenLight"
        @desk-light-change="onDeskLightChange"
        @screen-light-change="onScreenLightChange" />

      <!-- 环境监测卡片 -->
      <EnvironmentCard
        :temperature="temperature"
        :humidity="humidity"
        :last-update-time="lastUpdateTime" />

      <!-- 场景模式卡片 -->
      <SceneModeCard
        :online="online"
        :power-on="powerOn"
        :current-mode="sceneMode"
        @mode-change="onSceneChange" />
    </scroll-view>
  </view>
</template>

<script setup>
import { onMounted, onUnmounted } from 'vue';
import { onLoad, onShow, onHide } from '@dcloudio/uni-app';

// 组合式函数
import { useDeviceState } from './composables/useDeviceState.js';
import { useWebSocket } from './composables/useWebSocket.js';
import { useDeviceControl } from './composables/useDeviceControl.js';

// 组件
import DeviceStatusCard from './components/DeviceStatusCard.vue';
import BrightnessControlCard from './components/BrightnessControlCard.vue';
import EnvironmentCard from './components/EnvironmentCard.vue';
import SceneModeCard from './components/SceneModeCard.vue';

// 初始化组合式函数
const deviceState = useDeviceState();
const webSocket = useWebSocket(deviceState);
const deviceControl = useDeviceControl();

// 解构状态
const {
  deviceSn,
  online,
  powerOn,
  deskLight,
  screenLight,
  sceneMode,
  temperature,
  humidity,
  lastUpdateTime,
  deviceName,
  isInitialDataLoaded,
  getModeLabel,
  fetchDeviceList,
  fetchDeviceDetail
} = deviceState;

const { socketConnected, initWebSocket, cleanupWebSocket } = webSocket;

// 事件处理函数
const onPowerChange = async (newPowerState) => {
  if (!deviceSn.value) return;
  
  const result = await deviceControl.controlLightPower(deviceSn.value, newPowerState);
  if (result.success) {
    powerOn.value = newPowerState;
  }
};

const onDeskLightChange = async (newBrightness) => {
  if (!deviceSn.value) return;
  
  const result = await deviceControl.controlLightBrightness(deviceSn.value, newBrightness);
  if (result.success) {
    deskLight.value = newBrightness;
  }
};

const onScreenLightChange = async (newBrightness) => {
  if (!deviceSn.value) return;
  
  const result = await deviceControl.controlScreenBrightness(deviceSn.value, newBrightness);
  if (result.success) {
    screenLight.value = newBrightness;
  }
};

const onSceneChange = async (newMode) => {
  if (!deviceSn.value) return;
  
  const result = await deviceControl.controlLightMode(deviceSn.value, newMode);
  if (result.success) {
    sceneMode.value = newMode;
  }
};

// 生命周期钩子
onLoad(async () => {
  console.log('🚀 首页加载中...');
  
  // 获取设备列表
  const hasDevice = await fetchDeviceList();
  if (hasDevice) {
    // 获取设备详情
    await fetchDeviceDetail();
    deviceState.isInitialDataLoaded.value = true;
    
    // 初始化WebSocket
    initWebSocket();
  }
});

onShow(() => {
  // 页面显示时检查WebSocket状态，但不主动连接
  console.log('📱 首页显示，检查WebSocket状态...');
  if (deviceState.isInitialDataLoaded.value && !socketConnected.value) {
    // 不主动连接，由全局管理器处理
    console.log('WebSocket未连接，等待全局连接...');
  }
});

onHide(() => {
  // 页面隐藏时，不清理WebSocket连接，保持全局连接
  console.log('📱 首页隐藏，保持WebSocket连接');
});

onUnmounted(() => {
  // 组件卸载时，不清理WebSocket连接，保持全局连接
  console.log('📱 首页卸载，保持WebSocket连接');
});
</script>

<style lang="scss" scoped>
.app-container {
  min-height: 100vh;
  background-color: #f9fafb;
  box-sizing: border-box; /* 确保padding不会导致溢出 */
}

.content-area {
  min-height: 100vh; /* 改为min-height避免内容溢出 */
  padding: 20rpx;
  box-sizing: border-box; /* 关键：确保padding计算在宽度内 */
  overflow-x: hidden; /* 防止水平溢出 */
}

/* 响应式设计 - 针对小屏幕设备优化 */
@media (max-width: 768rpx) {
  .content-area {
    padding: 10rpx;
  }
}
</style>