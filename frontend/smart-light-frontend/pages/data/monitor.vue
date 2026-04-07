<template>
  <view class="data-monitor">
    
    <!-- 内容区 -->
    <scroll-view class="content" scroll-y>
      <view class="data-section">
        <!-- 图表切换 -->
        <ChartTabs 
          :activeTab="dataState.activeTab.value"
          @tabChange="switchChartTab"
        />

        <!-- 温湿度图表 -->
        <TemperatureHumidityChart 
          :subtitle="dataState.chartSubtitle.value"
          :temperatureData="dataState.temperatureData"
        />

        <!-- 今日使用统计 -->
        <TodayStats :stats="dataState.todayStats" />

        <!-- 模式使用频率 -->
        <ModeFrequency :modeFrequency="dataState.modeFrequency" />

        <!-- 最近操作记录 -->
        <RecentOperations :recentOperations="dataState.recentOperations" />
        
        <!-- 删除多余的操作日志组件 -->
      </view>
    </scroll-view>

  </view>
</template>

<script setup>
import { onMounted } from 'vue';

// 导入组件
import ChartTabs from './components/ChartTabs.vue';
import TemperatureHumidityChart from './components/TemperatureHumidityChart.vue';
import TodayStats from './components/TodayStats.vue';
import ModeFrequency from './components/ModeFrequency.vue';
import RecentOperations from './components/RecentOperations.vue';
// 删除多余的组件导入

// 导入组合式函数
import { useDataState } from './composables/useDataState.js';
import { useDataOperations } from './composables/useDataOperations.js';

// 使用组合式函数
const dataState = useDataState();
const { 
  switchChartTab, 
  switchTab, 
  // 删除不需要的方法
} = useDataOperations(dataState);

// 生命周期钩子
onMounted(() => {
  // 数据加载逻辑已在组合式函数中处理
});
</script>

<style lang="scss">
.data-monitor {
  display: flex;
  flex-direction: column;
  height: 100vh;
  background-color: #f9fafb;
  width: 100%;
  box-sizing: border-box;
}

.content {
  flex: 1;
  padding: 0rpx 32rpx;
  padding-top: 13rpx;
  width: 100%;
  box-sizing: border-box;
}
</style>