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
        <text style="font-size: 16px; font-weight: 600; color: #111827; margin-left: 8px;">设备设置</text>
      </view>
    </view>

    <!-- Content -->
    <view style="flex: 1; padding: 24px 16px;">
      <view style="background-color: #F9FAFB; border-radius: 12px; padding: 20px;">
        <view style="margin-bottom: 24px;">
          <text style="font-size: 14px; color: #6B7280; margin-bottom: 8px; display: block;">设备名称</text>
          <view style="display: flex; justify-content: space-between; align-items: center;">
            <text style="font-size: 16px; font-weight: 500; color: #374151;">智能风车</text>
            <text style="font-size: 14px; color: #3B82F6;">编辑</text>
          </view>
        </view>

        <view style="margin-bottom: 24px;">
          <text style="font-size: 14px; color: #6B7280; margin-bottom: 8px; display: block;">设备ID</text>
          <text style="font-size: 16px; font-weight: 500; color: #374151;">WM-2024-001</text>
        </view>

        <view style="margin-bottom: 24px;">
          <text style="font-size: 14px; color: #6B7280; margin-bottom: 8px; display: block;">设备类型</text>
          <text style="font-size: 16px; font-weight: 500; color: #374151;">智能风车控制器</text>
        </view>

        <view style="margin-bottom: 24px;">
          <text style="font-size: 14px; color: #6B7280; margin-bottom: 8px; display: block;">固件版本</text>
          <text style="font-size: 16px; font-weight: 500; color: #374151;">v1.0.0</text>
        </view>
      </view>

      <!-- Settings Options -->
      <view style="margin-top: 24px;">
        <view style="background-color: #F9FAFB; border-radius: 12px; padding: 16px;">
          <view 
            style="padding: 8px 0; display: flex; justify-content: space-between; align-items: center;"
          >
            <text style="font-size: 14px; font-weight: 500; color: #374151;">自动连接</text>
            <switch 
              :checked="true" 
              color="#3B82F6"
            />
          </view>

          <view style="height: 1px; background-color: #E5E7EB; margin: 8px 0;"></view>

          <view 
            style="padding: 8px 0; display: flex; justify-content: space-between; align-items: center;"
          >
            <text style="font-size: 14px; font-weight: 500; color: #374151;">通知提醒</text>
            <switch 
              :checked="true" 
              color="#3B82F6"
            />
          </view>

          <view style="height: 1px; background-color: #E5E7EB; margin: 8px 0;"></view>

          <view 
            style="padding: 8px 0; display: flex; justify-content: space-between; align-items: center;"
          >
            <text style="font-size: 14px; font-weight: 500; color: #374151;">自动更新</text>
            <switch 
              :checked="false" 
              color="#3B82F6"
            />
          </view>
        </view>

        <view style="margin-top: 24px;">
          <view 
            style="background-color: #F9FAFB; border-radius: 12px; padding: 16px; margin-bottom: 16px; display: flex; justify-content: space-between; align-items: center;"
          >
            <text style="font-size: 14px; font-weight: 500; color: #374151;">恢复出厂设置</text>
            <text style="font-size: 16px; color: #3B82F6;">→</text>
          </view>

          <view 
            style="background-color: #F9FAFB; border-radius: 12px; padding: 16px; display: flex; justify-content: space-between; align-items: center;"
          >
            <text style="font-size: 14px; font-weight: 500; color: #374151;">关于设备</text>
            <text style="font-size: 16px; color: #3B82F6;">→</text>
          </view>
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