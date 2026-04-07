<template>
  <view class="device-manage">
    
    <!-- 内容区 -->
    <scroll-view class="content" scroll-y>
      <view class="manage-section">
        <!-- 设备添加卡片 -->
        <DeviceAddCard @bindSuccess="handleBindSuccess" />

        <!-- 设备设置卡片 -->
        <SettingsCard 
          :autoBrightness="autoBrightness"
          :nightMode="nightMode"
          @autoBrightnessChange="handleAutoBrightnessChange"
          @nightModeChange="handleNightModeChange"
          @goToTimerSettings="goToTimerSettings"
        />

        <!-- 权限管理卡片 -->
        <PermissionCard 
          :users="permissionUsers"
          @permissionChange="handlePermissionChange"
          @showAddUserModal="toggleAddUserModal"
        />

        <!-- 设备操作卡片 -->
        <ActionCard 
          @restart="restartDevice"
          @reset="resetDevice"
          @delete="deleteDevice"
        />
      </view>
    </scroll-view>

    <!-- 添加用户弹窗 -->
    <AddUserModal 
      :visible="showAddUserModal"
      @close="toggleAddUserModal"
      @confirm="handleAddUser"
    />
  </view>
</template>

<script setup>
// 导入组件
import DeviceAddCard from './components/DeviceAddCard.vue';
import SettingsCard from './components/SettingsCard.vue';
import PermissionCard from './components/PermissionCard.vue';
import ActionCard from './components/ActionCard.vue';
import AddUserModal from './components/AddUserModal.vue';

// 导入Vue hooks
import { onMounted } from 'vue';

// 导入组合式函数
import { useDeviceSettings } from './composables/useDeviceSettings';
import { useDevicePermissions } from './composables/useDevicePermissions';
import { useDeviceActions } from './composables/useDeviceActions';

// 使用组合式函数
const deviceSettings = useDeviceSettings();
const devicePermissions = useDevicePermissions();
const deviceActions = useDeviceActions();

// 解构设备设置相关状态和方法
const {
  autoBrightness,
  nightMode,
  handleAutoBrightnessChange,
  handleNightModeChange,
  goToTimerSettings
} = deviceSettings;

// 解构设备权限相关状态和方法
const {
  permissionUsers,
  showAddUserModal,
  handlePermissionChange,
  addUser: handleAddUser,
  toggleAddUserModal
} = devicePermissions;

// 解构设备操作相关方法
const {
  restartDevice,
  resetDevice,
  deleteDevice
} = deviceActions;

// 处理绑定成功
const handleBindSuccess = (data) => {
  console.log('设备绑定成功:', data);
  // 可以在这里添加绑定成功后的逻辑，如刷新设备列表等
  uni.showToast({
    title: '设备绑定信息已生成',
    icon: 'success'
  });
};

// 页面加载时加载设备设置和权限信息
onMounted(() => {
  deviceSettings.loadDeviceSettings();
  devicePermissions.loadDevicePermissions();
});
</script>

<style scoped>
.device-manage {
  min-height: 100vh;
  background-color: #f5f5f5;
}

.content {
  padding: 16px;
  box-sizing: border-box;
}

.manage-section {
  width: 100%;
  box-sizing: border-box;
}
</style>