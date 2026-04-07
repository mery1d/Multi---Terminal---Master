<template>
  <view class="setting-item" :class="{ last: isLast }">
    <text class="setting-label">{{ label }}</text>
    
    <template v-if="hasContent">
      <!-- 使用传入的自定义内容 -->
      <slot name="content"></slot>
    </template>
    <template v-else>
      <!-- 默认内容：根据type属性显示不同的控件 -->
      <template v-if="type === 'switch'">
        <switch 
          :checked="value" 
          :disabled="disabled"
          @change="handleChange"
          :color="color">
        </switch>
      </template>
      
      <template v-else-if="type === 'picker'">
        <picker 
          :value="pickerValue" 
          :range="range" 
          @change="handleChange"
          :disabled="disabled"
          class="picker-container">
          <view class="picker-value">{{ range[pickerValue] }}</view>
        </picker>
      </template>
      
      <template v-else-if="type === 'slider'">
        <slider 
          :min="min" :max="max" 
          :value="value" 
          @change="handleChange"
          :activeColor="color" 
          backgroundColor="#E5E7EB"
          :block-color="color"
          :block-size="blockSize || 24"
          :show-value="showValue"
          :disabled="disabled"
          :class="sliderClass">
        </slider>
      </template>
    </template>
  </view>
</template>

<script setup>
import { defineProps, defineEmits, computed, useSlots } from 'vue';

const slots = useSlots();
// 检测是否提供了自定义内容
const hasContent = computed(() => !!slots.content);

const props = defineProps({
  label: {
    type: String,
    required: true
  },
  type: {
    type: String,
    default: 'switch',
    validator: (value) => ['switch', 'picker', 'slider'].includes(value)
  },
  // 根据type属性提供合适的默认值
  value: {
    type: [Boolean, Number, String],
    default: (props) => props.type === 'slider' ? 0 : false
  },
  // 为picker专门提供默认值为0，避免布尔值问题
  pickerValue: {
    type: [Number, String, Array],
    default: 0
  },
  disabled: {
    type: Boolean,
    default: false
  },
  color: {
    type: String,
    default: '#3B82F6'
  },
  range: {
    type: Array,
    default: () => []
  },
  min: {
    type: Number,
    default: 0
  },
  max: {
    type: Number,
    default: 100
  },
  showValue: {
    type: Boolean,
    default: true
  },
  blockSize: {
    type: Number,
    default: 24
  },
  sliderClass: {
    type: String,
    default: ''
  },
  isLast: {
    type: Boolean,
    default: false
  }
});

const emit = defineEmits(['change']);

const handleChange = (e) => {
  emit('change', e);
};
</script>

<style scoped>
.setting-item {
  display: flex;
  justify-content: space-between;
  align-items: center;
  padding: 24rpx 0;
  border-bottom: 1rpx solid #e5e7eb;
}

.setting-item.last {
  border-bottom: none;
}

.setting-label {
  font-size: 32rpx;
  font-weight: 600;
  color: #1f2937;
}

.picker-container {
  flex: 1;
  margin-left: 32rpx;
}

.picker-value {
  font-size: 32rpx;
  color: #3b82f6;
  text-align: right;
}
</style>