<template>
  <view class="control-card collapsible">
    <view class="card-header" @tap="toggleCollapse">
      <text class="card-title">{{ title }}</text>
      <text class="collapse-icon">{{ collapsed ? '▼' : '▲' }}</text>
    </view>
    
    <view v-if="!collapsed" class="collapsible-content">
      <slot></slot>
    </view>
  </view>
</template>

<script setup>
import { defineProps, defineEmits, ref, watch } from 'vue';

const props = defineProps({
  title: {
    type: String,
    required: true
  },
  initiallyCollapsed: {
    type: Boolean,
    default: false
  },
  isCollapsed: {
    type: Boolean,
    default: undefined
  }
});

const emit = defineEmits(['update:isCollapsed', 'toggle']);

// 如果提供了isCollapsed prop，使用它；否则使用initiallyCollapsed
const collapsed = ref(props.isCollapsed !== undefined ? props.isCollapsed : props.initiallyCollapsed);

// 监听外部isCollapsed变化
watch(() => props.isCollapsed, (newValue) => {
  if (newValue !== undefined) {
    collapsed.value = newValue;
  }
});

const toggleCollapse = () => {
  collapsed.value = !collapsed.value;
  emit('update:isCollapsed', collapsed.value);
  emit('toggle');
};
</script>

<style scoped>
.control-card {
  background: rgba(255, 255, 255, 0.95);
  border-radius: 32rpx;
  margin-bottom: 24rpx;
  box-shadow: 0 8rpx 32rpx rgba(0, 0, 0, 0.1);
  backdrop-filter: blur(20px);
  border: 1rpx solid rgba(255, 255, 255, 0.2);
}

.collapsible {
  padding: 0;
}

.card-header {
  display: flex;
  justify-content: space-between;
  align-items: center;
  padding: 20rpx 32rpx 20rpx 32rpx;
  cursor: pointer;
}

.card-title {
  font-size: 32rpx;
  font-weight: 600;
  color: #1f2937;
  margin: 0;
}

.collapse-icon {
  font-size: 24rpx;
  color: #6b7280;
}

.collapsible-content {
  padding: 0 32rpx 32rpx 32rpx;
}
</style>