<template>
  <view class="chart-tabs">
    <view 
      v-for="(tab, index) in chartTabs" 
      :key="index"
      class="tab-item"
      :class="{ active: activeTab === tab.value }"
      @tap="onTabChange(tab.value)"
    >
      <text>{{tab.label}}</text>
    </view>
  </view>
</template>

<script setup>
import { defineProps, defineEmits } from 'vue';

// 定义属性
const props = defineProps({
  activeTab: {
    type: String,
    default: '24h'
  },
  chartTabs: {
    type: Array,
    default: () => [
      { label: '24小时', value: '24h' },
      { label: '7天', value: '7d' },
      { label: '30天', value: '30d' }
    ]
  }
});

// 定义事件
const emit = defineEmits(['tabChange']);

// 处理标签切换
const onTabChange = (tabValue) => {
  emit('tabChange', tabValue);
};
</script>

<style lang="scss" scoped>
.chart-tabs {
  display: flex;
  background: #f3f4f6;
  border-radius: 12rpx;
  padding: 8rpx;
  margin-bottom: 32rpx;
}

.tab-item {
  flex: 1;
  text-align: center;
  padding: 16rpx 0;
  border-radius: 8rpx;
  font-size: 28rpx;
  color: #6b7280;
  transition: all 0.2s;
  
  &.active {
    background: white;
    color: #111827;
    box-shadow: 0 1px 3px rgba(0, 0, 0, 0.1);
  }
}
</style>