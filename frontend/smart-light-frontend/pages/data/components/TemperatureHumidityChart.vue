<template>
  <view class="chart-card">
    <view class="chart-header">
      <text class="chart-title">温湿度趋势</text>
      <text class="chart-subtitle">{{subtitle}}</text>
    </view>
    <view class="chart-container">
      <canvas canvas-id="temperatureChart" class="chart-canvas"></canvas>
    </view>
  </view>
</template>

<script setup>
import { defineProps, onMounted } from 'vue';

// 定义属性
const props = defineProps({
  subtitle: {
    type: String,
    default: '最近24小时'
  },
  temperatureData: {
    type: Array,
    default: () => [
      { time: '00:00', temp: 22.5, humidity: 45 },
      { time: '04:00', temp: 21.8, humidity: 48 },
      { time: '08:00', temp: 23.2, humidity: 52 },
      { time: '12:00', temp: 24.5, humidity: 50 },
      { time: '16:00', temp: 25.1, humidity: 47 },
      { time: '20:00', temp: 24.2, humidity: 49 },
      { time: '24:00', temp: 23.8, humidity: 51 }
    ]
  }
});

// 初始化图表
const initChart = () => {
  try {
    // 使用ECharts绘制温湿度图表
    const ctx = uni.createCanvasContext('temperatureChart');
    
    // 简化版的图表绘制
    const width = 300;
    const height = 200;
    const padding = 20;
    
    // 绘制坐标轴
    ctx.setStrokeStyle('#e5e7eb');
    ctx.setLineWidth(1);
    ctx.moveTo(padding, padding);
    ctx.lineTo(padding, height - padding);
    ctx.lineTo(width - padding, height - padding);
    ctx.stroke();
    
    // 绘制温度曲线
    ctx.setStrokeStyle('#f97316');
    ctx.setLineWidth(2);
    const tempScale = (height - 2 * padding) / 10;
    const tempBase = 20;
    
    props.temperatureData.forEach((item, index) => {
      const x = padding + (index * (width - 2 * padding)) / (props.temperatureData.length - 1);
      const y = height - padding - (item.temp - tempBase) * tempScale;
      
      if (index === 0) {
        ctx.moveTo(x, y);
      } else {
        ctx.lineTo(x, y);
      }
    });
    ctx.stroke();
    
    // 绘制湿度曲线
    ctx.setStrokeStyle('#3b82f6');
    ctx.setLineWidth(2);
    const humidityScale = (height - 2 * padding) / 100;
    
    props.temperatureData.forEach((item, index) => {
      const x = padding + (index * (width - 2 * padding)) / (props.temperatureData.length - 1);
      const y = height - padding - item.humidity * humidityScale;
      
      if (index === 0) {
        ctx.moveTo(x, y);
      } else {
        ctx.lineTo(x, y);
      }
    });
    ctx.stroke();
    
    ctx.draw();
  } catch (error) {
    console.error('初始化温湿度图表失败:', error);
  }
};

// 生命周期钩子
onMounted(() => {
  initChart();
});
</script>

<style lang="scss" scoped>
.chart-card {
  background: white;
  border-radius: 24rpx;
  padding: 32rpx;
  margin-bottom: 32rpx;
  box-shadow: 0 2px 8px rgba(0, 0, 0, 0.05);
  width: 100%;
  box-sizing: border-box;
}

.chart-header {
  display: flex;
  justify-content: space-between;
  align-items: center;
  margin-bottom: 32rpx;
  
  .chart-title {
    font-size: 32rpx;
    font-weight: 600;
    color: #111827;
  }
  
  .chart-subtitle {
    font-size: 28rpx;
    color: #6b7280;
  }
}

.chart-container {
  height: 400rpx;
  
  .chart-canvas {
    width: 100%;
    height: 100%;
  }
}
</style>