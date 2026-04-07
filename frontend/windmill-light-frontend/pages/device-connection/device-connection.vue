<template>
  <view class="min-h-screen flex flex-col bg-white">
    <!-- Header -->
    <view style="height: 44px; display: flex; align-items: center; justify-content: space-between; padding: 0 16px; border-bottom: 1px solid #F3F4F6;">
      <view style="display: flex; align-items: center;">
        <view 
          @click="close"
          style="width: 40px; height: 40px; display: flex; align-items: center; justify-content: center;"
        >
          <text style="font-size: 18px; color: #374151;">←</text>
        </view>
        <text style="font-size: 16px; font-weight: 600; color: #111827; margin-left: 8px;">设备连接</text>
      </view>
    </view>

    <!-- Content -->
    <view style="flex: 1; padding: 24px 16px;">
      <view style="background-color: #F9FAFB; border-radius: 12px; padding: 20px;">
        <view style="margin-bottom: 24px;">
          <text style="font-size: 14px; color: #6B7280; margin-bottom: 8px; display: block;">设备状态</text>
          <view style="display: flex; align-items: center;">
            <view style="width: 12px; height: 12px; border-radius: 50%; background-color: #10B981; margin-right: 8px;"></view>
            <text style="font-size: 16px; font-weight: 500; color: #10B981;">已连接</text>
          </view>
        </view>

        <view style="margin-bottom: 24px;">
          <text style="font-size: 14px; color: #6B7280; margin-bottom: 8px; display: block;">连接方式</text>
          <text style="font-size: 16px; font-weight: 500; color: #374151;">Wi-Fi</text>
        </view>

        <view style="margin-bottom: 24px;">
          <text style="font-size: 14px; color: #6B7280; margin-bottom: 8px; display: block;">信号强度</text>
          <view style="display: flex; align-items: center;">
            <text style="font-size: 16px; font-weight: 500; color: #374151; margin-right: 8px;">强</text>
            <view style="display: flex;">
              <view style="width: 6px; height: 6px; border-radius: 50%; background-color: #10B981; margin-right: 4px;"></view>
              <view style="width: 6px; height: 6px; border-radius: 50%; background-color: #10B981; margin-right: 4px;"></view>
              <view style="width: 6px; height: 6px; border-radius: 50%; background-color: #10B981; margin-right: 4px;"></view>
              <view style="width: 6px; height: 6px; border-radius: 50%; background-color: #10B981; margin-right: 4px;"></view>
              <view style="width: 6px; height: 6px; border-radius: 50%; background-color: #10B981;"></view>
            </view>
          </view>
        </view>

        <view style="margin-bottom: 24px;">
          <text style="font-size: 14px; color: #6B7280; margin-bottom: 8px; display: block;">IP地址</text>
          <text style="font-size: 14px; color: #374151;">192.168.1.100</text>
        </view>

        <view style="margin-bottom: 24px;">
          <text style="font-size: 14px; color: #6B7280; margin-bottom: 8px; display: block;">MAC地址</text>
          <text style="font-size: 14px; color: #374151;">AA:BB:CC:DD:EE:FF</text>
        </view>
      </view>

      <!-- Connection Options -->
      <view style="margin-top: 24px;">
        <view 
          style="background-color: #F9FAFB; border-radius: 12px; padding: 16px; margin-bottom: 16px; display: flex; justify-content: space-between; align-items: center;"
        >
          <text style="font-size: 14px; font-weight: 500; color: #374151;">重新连接</text>
          <text style="font-size: 16px; color: #3B82F6;">→</text>
        </view>

        <view 
          style="background-color: #F9FAFB; border-radius: 12px; padding: 16px; margin-bottom: 16px; display: flex; justify-content: space-between; align-items: center;"
        >
          <text style="font-size: 14px; font-weight: 500; color: #374151;">切换网络</text>
          <text style="font-size: 16px; color: #3B82F6;">→</text>
        </view>

        <view 
          style="background-color: #F9FAFB; border-radius: 12px; padding: 16px; display: flex; justify-content: space-between; align-items: center;"
        >
          <text style="font-size: 14px; font-weight: 500; color: #374151;">连接历史</text>
          <text style="font-size: 16px; color: #3B82F6;">→</text>
        </view>
      </view>
    </view>
  </view>
</template>

<script>
export default {
  methods: {
    close() {
      // 关闭页面，返回上一页
      uni.navigateBack();
    }
  }
};
</script>

<style>
</style>