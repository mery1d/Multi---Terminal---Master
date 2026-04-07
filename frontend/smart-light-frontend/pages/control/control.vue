<template>
  <view class="app-container">
    <scroll-view class="content-area" scroll-y>
      <!-- 设备状态卡片 -->
      <DeviceStatusCard 
        :deviceName="deviceName"
        :online="online"
        :socketConnected="socketConnected"
        :powerOn="powerOn"
        :deskLight="deskLight"
        :sceneMode="sceneMode"
        @powerChange="(e) => handlePowerChange(e, deviceSn, powerOn, addLog)"
      />

      <!-- 亮度控制卡片 -->
      <BrightnessControlCard 
        :deskLight="deskLight"
        :screenLight="screenLight"
        :online="online"
        :powerOn="powerOn"
        @deskLightChange="(e) => handleDeskLightChange(e, deviceSn, deskLight, addLog)"
        @screenLightChange="(e) => handleScreenLightChange(e, deviceSn, screenLight, autoDimTimeOptions, autoDimTimeIndex, screenSleepTimeOptions, screenSleepTimeIndex, convertTimeOptionToSeconds, addLog)"
      />

      <!-- 场景模式卡片 -->
      <SceneModeCard 
        :sceneMode="sceneMode"
        :online="online"
        :powerOn="powerOn"
        @modeChange="(newMode) => handleModeChange(newMode, deviceSn, online, powerOn, sceneMode, getSceneModeLabel, addLog)"
      />

      <!-- 屏幕设置 - 可折叠 -->
      <CollapsibleSettingCard 
        title="屏幕设置" 
        :initiallyCollapsed="false"
        @toggle="toggleCollapse('screen')"
        v-model:isCollapsed="collapsed.screen"
      >
        <SettingItem label="屏幕休眠时间" type="picker" :disabled="!online">
          <picker 
            :value="screenSleepTimeIndex" 
            :range="screenSleepTimeOptions" 
            @change="handleScreenSleepTimeChange"
            :disabled="!online"
            class="picker-container"
          >
            <view class="picker-value">{{ screenSleepTimeOptions[screenSleepTimeIndex] }}</view>
          </picker>
        </SettingItem>

        <SettingItem label="自动调光时间" type="picker" :disabled="!online">
          <picker 
            :value="autoDimTimeIndex" 
            :range="autoDimTimeOptions" 
            @change="handleAutoDimTimeChange"
            :disabled="!online"
            class="picker-container"
          >
            <view class="picker-value">{{ autoDimTimeOptions[autoDimTimeIndex] }}</view>
          </picker>
        </SettingItem>
        
        <SettingItem label="屏幕亮度自动调节" type="switch" :disabled="!online">
          <switch 
            :checked="screenAutoBrightness" 
            :disabled="!online"
            @change="handleScreenAutoBrightnessChange"
            color="#3B82F6"
          />
        </SettingItem>
        
        <SettingItem label="屏幕色温" type="slider" :disabled="!online">
          <slider 
            min="2700" max="6500" 
            :value="screenColorTemp" 
            @change="handleScreenColorTempChange"
            activeColor="#FFB347" 
            backgroundColor="#E5E7EB"
            block-color="#FFB347"
            block-size="24"
            show-value
            :disabled="!online"
            class="temp-slider"
          />
        </SettingItem>
      </CollapsibleSettingCard>

      <!-- 灯光高级控制 - 可折叠 -->
      <CollapsibleSettingCard 
        title="灯光高级控制" 
        :initiallyCollapsed="false"
        @toggle="toggleCollapse('light')"
        v-model:isCollapsed="collapsed.light"
      >
        <SettingItem label="最大运行时间" type="picker" :disabled="!online">
          <picker 
            :value="maxRuntimeIndex" 
            :range="maxRuntimeOptions" 
            @change="handleMaxRuntimeChange"
            :disabled="!online"
            class="picker-container"
          >
            <view class="picker-value">{{ maxRuntimeOptions[maxRuntimeIndex] }}</view>
          </picker>
        </SettingItem>
        
        <SettingItem label="无操作自动关闭" type="switch" :disabled="!online">
          <switch 
            :checked="autoCloseEnabled" 
            :disabled="!online"
            @change="handleAutoCloseToggle"
            color="#FF6B35"
          />
        </SettingItem>
        
        <SettingItem v-if="autoCloseEnabled" label="无操作关闭时间" type="picker" :disabled="!online">
          <picker 
            :value="autoCloseTimeIndex" 
            :range="autoCloseTimeOptions" 
            @change="handleAutoCloseTimeChange"
            :disabled="!online"
            class="picker-container"
          >
            <view class="picker-value">{{ autoCloseTimeOptions[autoCloseTimeIndex] }}</view>
          </picker>
        </SettingItem>
        
        <SettingItem label="最大亮度限制" type="slider" :disabled="!online">
          <slider 
            min="20" max="100" 
            :value="maxBrightnessLimit" 
            @change="handleMaxBrightnessChange"
            activeColor="#FF6B35" 
            backgroundColor="#E5E7EB"
            block-color="#FF6B35"
            block-size="24"
            show-value
            :disabled="!online"
          />
        </SettingItem>
      </CollapsibleSettingCard>

      <!-- 温湿度传感器控制 - 可折叠 -->
      <CollapsibleSettingCard 
        title="环境监测控制" 
        :initiallyCollapsed="false"
        @toggle="toggleCollapse('environment')"
        v-model:isCollapsed="collapsed.environment"
      >
        <SettingItem label="温湿度监测" type="switch" :disabled="!online">
          <switch 
            :checked="environmentMonitoring" 
            :disabled="!online"
            @change="handleEnvironmentMonitoringChange"
            color="#10B981"
          />
        </SettingItem>
        
        <view v-if="environmentMonitoring" class="sensor-settings">
          <SettingItem label="温度报警阈值" type="slider" :disabled="!online">
            <view class="range-control">
              <text class="range-label">低温</text>
              <slider 
                min="0" max="30" 
                :value="tempLowThreshold" 
                @change="handleTempLowThresholdChange"
                activeColor="#3B82F6" 
                backgroundColor="#E5E7EB"
                block-color="#3B82F6"
                block-size="20"
                show-value
                :disabled="!online"
                class="range-slider"
              />
            </view>
            <view class="range-control">
              <text class="range-label">高温</text>
              <slider 
                min="25" max="45" 
                :value="tempHighThreshold" 
                @change="handleTempHighThresholdChange"
                activeColor="#EF4444" 
                backgroundColor="#E5E7EB"
                block-color="#EF4444"
                block-size="20"
                show-value
                :disabled="!online"
                class="range-slider"
              />
            </view>
          </SettingItem>
          
          <SettingItem label="湿度报警阈值" type="slider" :disabled="!online">
            <view class="range-control">
              <text class="range-label">低湿</text>
              <slider 
                min="0" max="50" 
                :value="humidityLowThreshold" 
                @change="handleHumidityLowThresholdChange"
                activeColor="#3B82F6" 
                backgroundColor="#E5E7EB"
                block-color="#3B82F6"
                block-size="20"
                show-value
                :disabled="!online"
                class="range-slider"
              />
            </view>
            <view class="range-control">
              <text class="range-label">高湿</text>
              <slider 
                min="50" max="100" 
                :value="humidityHighThreshold" 
                @change="handleHumidityHighThresholdChange"
                activeColor="#EF4444" 
                backgroundColor="#E5E7EB"
                block-color="#EF4444"
                block-size="20"
                show-value
                :disabled="!online"
                class="range-slider"
              />
            </view>
          </SettingItem>
        </view>
      </CollapsibleSettingCard>

      <!-- 系统设置 - 可折叠 -->
      <CollapsibleSettingCard 
        title="系统设置" 
        :initiallyCollapsed="false"
        @toggle="toggleCollapse('system')"
        v-model:isCollapsed="collapsed.system"
      >
        <SettingItem label="节能模式" type="switch" :disabled="!online">
          <switch 
            :checked="powerSavingMode" 
            :disabled="!online"
            @change="handlePowerSavingModeChange"
            color="#10B981"
          />
        </SettingItem>
        
        <SettingItem label="声音提示" type="switch" :disabled="!online">
          <switch 
            :checked="soundEnabled" 
            :disabled="!online"
            @change="handleSoundToggle"
            color="#3B82F6"
          />
        </SettingItem>
        
        <SettingItem label="指示灯" type="switch" :disabled="!online">
          <switch 
            :checked="indicatorLight" 
            :disabled="!online"
            @change="handleIndicatorLightToggle"
            color="#F59E0B"
          />
        </SettingItem>
      </CollapsibleSettingCard>
    </scroll-view>
  </view>
</template>

<script setup>
import { ref, onMounted, onUnmounted } from 'vue';
import { onLoad, onShow, onHide } from '@dcloudio/uni-app';

// 导入组件
import DeviceStatusCard from './components/DeviceStatusCard.vue';
import BrightnessControlCard from './components/BrightnessControlCard.vue';
import SceneModeCard from './components/SceneModeCard.vue';
import CollapsibleSettingCard from './components/CollapsibleSettingCard.vue';
import SettingItem from './components/SettingItem.vue';

// 导入可组合式函数
import { useDeviceState } from './composables/useDeviceState.js';
import { useWebSocket } from './composables/useWebSocket.js';
import { useDeviceControls } from './composables/useDeviceControls.js';
import { useUtils } from './composables/useUtils.js';
import { usePageSetup } from './composables/usePageSetup.js';

// 使用可组合式函数
const { 
  deviceName, 
  online, 
  powerOn, 
  deskLight, 
  screenLight, 
  sceneMode, 
  temperature, 
  humidity, 
  screenSleepTimeOptions, 
  screenSleepTimeIndex, 
  autoDimTimeOptions, 
  autoDimTimeIndex, 
  screenAutoBrightness, 
  screenColorTemp, 
  maxRuntimeOptions, 
  maxRuntimeIndex, 
  autoCloseEnabled, 
  autoCloseTimeOptions, 
  autoCloseTimeIndex, 
  maxBrightnessLimit, 
  environmentMonitoring, 
  tempLowThreshold, 
  tempHighThreshold, 
  humidityLowThreshold, 
  humidityHighThreshold, 
  powerSavingMode, 
  soundEnabled, 
  indicatorLight, 
  collapsed, 
  deviceSn,
  addLog,
  updateDeviceState,
  fetchDeviceList,
  fetchDeviceDetail,
  isInitialDataLoaded,
  lastUpdateTime,
  toggleCollapse
} = useDeviceState();

const { 
  socketConnected, 
  initWebSocket, 
  cleanupWebSocket,
  setupStateReferences
} = useWebSocket();

// 设置状态引用
setupStateReferences({
  isInitialDataLoaded,
  deviceSn,
  updateDeviceState
});

const { 
  deviceControl,
  handlePowerChange,
  handleDeskLightChange,
  handleScreenLightChange,
  handleModeChange,
  handleScreenSleepTimeChange,
  handleAutoDimTimeChange,
  handleScreenAutoBrightnessChange,
  handleScreenColorTempChange,
  handleMaxRuntimeChange,
  handleAutoCloseToggle,
  handleAutoCloseTimeChange,
  handleMaxBrightnessChange,
  handleEnvironmentMonitoringChange,
  handleTempLowThresholdChange,
  handleTempHighThresholdChange,
  handleHumidityLowThresholdChange,
  handleHumidityHighThresholdChange,
  handlePowerSavingModeChange,
  handleSoundToggle,
  handleIndicatorLightToggle
} = useDeviceControls();

const { 
  getSceneModeLabel,
  convertTimeOptionToSeconds,
  formatTime
} = useUtils();

// 页面初始化设置
const { setupPageInit } = usePageSetup();
const { initializePageData, refreshPage } = setupPageInit({ 
  deviceSn, 
  fetchDeviceList, 
  fetchDeviceDetail, 
  initWebSocket, 
  cleanupWebSocket 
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