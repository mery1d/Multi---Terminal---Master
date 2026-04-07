<template>
  <view class="min-h-screen flex flex-col">
    <!-- Visualizer Area -->
    <view style="height: 400px; background-color: #F9FAFB; position: relative; margin-top: 40px;">
      <!-- Windmill Visual Component -->
      <WindmillVisual 
        :windmillOn="connectedDevice ? windmillOn : false"
        :speed="speed"
        :direction="direction"
        :lightOn="connectedDevice ? lightOn : false"
        :brightness="brightness"
      />
      <!-- Online Status Badge -->
      <view style="position: absolute; top: 16px; left: 16px; display: flex; align-items: center; background-color: rgba(255, 255, 255, 0.8); padding: 6px 12px; border-radius: 9999px; border: 1px solid #F3F4F6;">
        <view :style="{ width: '8px', height: '8px', borderRadius: '50%', backgroundColor: connectedDevice ? '#10B981' : '#EF4444', marginRight: '8px' }"></view>
        <text style="font-size: 12px; color: #4B5563;">{{ connectedDevice ? '已连接' : '未连接' }}</text>
      </view>
      <!-- Menu Button -->
      <view 
        @click="toggleMenu"
        style="position: absolute; top: 16px; right: 16px; display: flex; align-items: center; justify-content: center; width: 40px; height: 40px; z-index: 100;">
        <text style="font-size: 24px; color: #4B5563; font-weight: 600;">⋯</text>
      </view>
    </view>

    <!-- Menu Popup Background -->
    <view 
      v-if="menuVisible"
      style="position: fixed; top: 0; left: 0; right: 0; bottom: 0; z-index: 999;"
      @click="toggleMenu"
    ></view>

    <!-- Menu Popup -->
    <view 
      v-if="menuVisible"
      style="position: fixed; top: 60px; right: 16px; width: 200px; background-color: #FFFFFF; border-radius: 12px; box-shadow: 0 10px 25px -5px rgba(0, 0, 0, 0.1), 0 8px 10px -6px rgba(0, 0, 0, 0.1); padding: 8px 0; z-index: 1000; border: 1px solid #E5E7EB;"
      @click.stop
    >
      <view 
        @click="openSoftwareInfo"
        style="padding: 12px 16px; border-bottom: 1px solid #F3F4F6; display: flex; align-items: center;"
      >
        <text style="font-size: 14px; color: #374151; font-weight: 500;">软件信息</text>
      </view>
      <view 
        @click="openDeviceConnection"
        style="padding: 12px 16px; border-bottom: 1px solid #F3F4F6; display: flex; align-items: center;"
      >
        <text style="font-size: 14px; color: #374151; font-weight: 500;">设备连接</text>
      </view>
      <view 
        @click="openDeviceSettings"
        style="padding: 12px 16px; display: flex; align-items: center;"
      >
        <text style="font-size: 14px; color: #374151; font-weight: 500;">设备设置</text>
      </view>
    </view>

    <!-- Dialog Form -->
    <view 
      v-if="dialogVisible"
      style="position: fixed; top: 0; left: 0; right: 0; bottom: 0; background-color: rgba(0, 0, 0, 0.5); display: flex; align-items: center; justify-content: center; z-index: 2000;"
      @click="closeDialog"
    >
      <view 
        style="width: 320px; height: 500px; background-color: #FFFFFF; border-radius: 16px; padding: 24px; box-shadow: 0 20px 25px -5px rgba(0, 0, 0, 0.1), 0 10px 10px -5px rgba(0, 0, 0, 0.04); overflow-y: auto;"
        @click.stop
      >
        <!-- Dialog Header -->
        <view style="display: flex; justify-content: space-between; align-items: center; margin-bottom: 20px;">
          <text style="font-size: 18px; font-weight: 600; color: #111827;">{{ dialogTitle }}</text>
          <view 
            @click="closeDialog"
            style="width: 32px; height: 32px; display: flex; align-items: center; justify-content: center; border-radius: 50%; background-color: #F3F4F6;"
          >
            <text style="font-size: 16px; color: #6B7280;">×</text>
          </view>
        </view>

        <!-- Dialog Content -->
        <view>
          <!-- Software Info -->
          <view v-if="activeDialog === 'software'">
            <view style="margin-bottom: 16px;">
              <text style="font-size: 14px; color: #6B7280; margin-bottom: 4px; display: block;">应用名称</text>
              <text style="font-size: 16px; font-weight: 500; color: #374151;">智能风车控制系统</text>
            </view>
            <view style="margin-bottom: 16px;">
              <text style="font-size: 14px; color: #6B7280; margin-bottom: 4px; display: block;">版本号</text>
              <text style="font-size: 16px; font-weight: 500; color: #374151;">v1.0.0</text>
            </view>
            <view style="margin-bottom: 16px;">
              <text style="font-size: 14px; color: #6B7280; margin-bottom: 4px; display: block;">开发团队</text>
              <text style="font-size: 16px; font-weight: 500; color: #374151;">技术研发部</text>
            </view>
          </view>
        </view>

        <!-- Dialog Footer -->
        <view style="margin-top: 24px; display: flex; justify-content: flex-end;">
          <button 
            @click="closeDialog"
            style="padding: 8px 16px; background-color: #3B82F6; color: #FFFFFF; border-radius: 8px; font-size: 14px; font-weight: 500;"
          >
            确定
          </button>
        </view>
      </view>
    </view>

    <!-- Device Connection Popup -->
    <view 
      v-if="connectionPopupVisible"
      style="position: fixed; top: 0; left: 0; right: 0; bottom: 0; background-color: rgba(0, 0, 0, 0.5); display: flex; align-items: center; justify-content: center; z-index: 2000;"
      @click="closeConnectionPopup"
    >
      <view 
        style="width: 320px; height: 500px; background-color: #FFFFFF; border-radius: 16px; padding: 24px; box-shadow: 0 20px 25px -5px rgba(0, 0, 0, 0.1), 0 10px 10px -5px rgba(0, 0, 0, 0.04); overflow-y: auto;"
        @click.stop
      >
        <!-- Popup Header -->
        <view style="display: flex; justify-content: space-between; align-items: center; margin-bottom: 20px;">
          <text style="font-size: 18px; font-weight: 600; color: #111827;">设备连接</text>
          <view 
            @click="closeConnectionPopup"
            style="width: 32px; height: 32px; display: flex; align-items: center; justify-content: center; border-radius: 50%; background-color: #F3F4F6;"
          >
            <text style="font-size: 16px; color: #6B7280;">×</text>
          </view>
        </view>

        <!-- Popup Content -->
        <view>

          <!-- Status Area -->
          <view style="margin-bottom: 24px; padding: 16px; background-color: #F9FAFB; border-radius: 12px;">
            <view style="display: flex; align-items: center; margin-bottom: 8px;">
              <view :class="['connection-status-indicator', getConnectionStatusClass()]"></view>
              <text style="font-size: 14px; color: #6B7280; margin-left: 8px;">状态: {{ bluetoothStatus }}</text>
            </view>
            <text v-if="connectedDevice" style="font-size: 14px; color: #374151;">已连接设备: {{ connectedDevice.name || '未知设备' }}</text>
          </view>

          <!-- Device Actions Area -->
          <view v-if="selectedDevice && selectedDevice.connected" style="margin-bottom: 24px; padding: 16px; background-color: #F9FAFB; border-radius: 12px;">
            <text style="font-size: 16px; font-weight: 500; color: #374151; margin-bottom: 16px; display: block;">设备操作:</text>
            <button 
              type="warn" 
              @click="disconnectDevice(false)"
              style="width: 100%; margin-bottom: 12px;"
            >
              断开连接
            </button>
            <button 
              type="error" 
              @click="deleteDevice"
              style="width: 100%; margin-bottom: 12px;"
            >
              删除设备
            </button>
            <button 
              type="primary" 
              @click="selectedDevice = null"
              style="width: 100%;"
            >
              返回
            </button>
          </view>

          <!-- Device List -->
          <view v-if="!selectedDevice" style="margin-bottom: 24px;">
            <!-- Available Devices Header -->
            <view style="display: flex; justify-content: space-between; align-items: center; margin-bottom: 16px;">
              <text style="font-size: 16px; font-weight: 500; color: #374151;">可用设备</text>
              <text 
                @click="startSearch" 
                :disabled="isSearching"
                style="font-size: 14px; color: #3B82F6; font-weight: 500;"
              >
                {{ isSearching ? '搜索中...' : '刷新' }}
              </text>
            </view>
            
            <view style="max-height: 300px; overflow-y: auto;">
              <view v-if="devices.length === 0" style="padding: 24px; text-align: center; color: #9CA3AF;">
                <text>未搜索到蓝牙设备</text>
              </view>
              <view 
                v-for="(device, index) in devices" 
                :key="index" 
                :style="{
                  padding: '16px', 
                  backgroundColor: device.connecting ? '#E0F2FE' : device.connected ? '#3B82F6' : '#F9FAFB', 
                  borderRadius: '12px', 
                  marginBottom: '12px', 
                  display: 'flex', 
                  alignItems: 'center',
                  justifyContent: 'space-between'
                }"
                @click="!device.connecting && !device.connected ? connectToDevice(device) : null"
              >
                <view style="display: flex; align-items: center; flex: 1;">
                  <view style="flex: 1;">
                    <text :style="device.connected ? { fontSize: '14px', fontWeight: '500', color: '#FFFFFF', display: 'block', marginBottom: '4px' } : { fontSize: '14px', fontWeight: '500', color: '#374151', display: 'block', marginBottom: '4px' }">
                      {{ device.name || '未知设备' }}
                    </text>
                    <text v-if="device.connecting" style="font-size: 12px; color: #6B7280; display: block;">连接中...</text>
                    <text v-else-if="device.connected" style="font-size: 12px; color: #E0F2FE; display: block;">已连接</text>
                  </view>
                </view>
                <view v-if="device.connected" @click.stop="showDeviceActions(device)">
                  <text style="font-size: 16px; color: #FFFFFF;">›</text>
                </view>
              </view>
              
              <!-- Uncommon Device Type -->
              <view v-if="devices.length > 0" style="padding: 16px; background-color: #F9FAFB; border-radius: 12px; margin-bottom: 12px; display: flex; justify-content: space-between; align-items: center;">
                <view style="display: flex; align-items: center;">
                  <view style="margin-right: 12px;">
                    <text style="font-size: 16px;">•••</text>
                  </view>
                  <view>
                    <text style="font-size: 14px; font-weight: 500; color: #374151;">不常用类型设备 ({{ devices.length }})</text>
                  </view>
                </view>
                <text style="font-size: 16px; color: #9CA3AF;">›</text>
              </view>
            </view>
          </view>

          <!-- Connected Device Info -->
          <view v-if="connectedDevice" style="margin-bottom: 24px;">
            <text style="font-size: 16px; font-weight: 500; color: #374151; margin-bottom: 16px; display: block;">设备信息:</text>
            <view style="background-color: #F9FAFB; border-radius: 12px; padding: 16px;">
              <view style="margin-bottom: 16px;">
                <text style="font-size: 14px; color: #6B7280; margin-bottom: 4px; display: block;">设备名称</text>
                <text style="font-size: 14px; font-weight: 500; color: #374151;">{{ connectedDevice.name || '未知设备' }}</text>
              </view>
              <view style="margin-bottom: 16px;">
                <text style="font-size: 14px; color: #6B7280; margin-bottom: 4px; display: block;">设备ID</text>
                <text style="font-size: 14px; color: #374151;">{{ connectedDevice.deviceId }}</text>
              </view>
              <view style="margin-bottom: 16px;">
                <text style="font-size: 14px; color: #6B7280; margin-bottom: 4px; display: block;">连接状态</text>
                <text style="font-size: 14px; font-weight: 500; color: #10B981;">已连接</text>
              </view>
            </view>
          </view>
        </view>
      </view>
    </view>

    <!-- Device Settings Popup -->
    <view 
      v-if="settingsPopupVisible"
      style="position: fixed; top: 0; left: 0; right: 0; bottom: 0; background-color: rgba(0, 0, 0, 0.5); display: flex; align-items: center; justify-content: center; z-index: 2000;"
      @click="closeSettingsPopup"
    >
      <view 
        style="width: 320px; height: 500px; background-color: #FFFFFF; border-radius: 16px; padding: 24px; box-shadow: 0 20px 25px -5px rgba(0, 0, 0, 0.1), 0 10px 10px -5px rgba(0, 0, 0, 0.04); overflow-y: auto;"
        @click.stop
      >
        <!-- Popup Header -->
        <view style="display: flex; justify-content: space-between; align-items: center; margin-bottom: 20px;">
          <text style="font-size: 18px; font-weight: 600; color: #111827;">设备设置</text>
          <view 
            @click="closeSettingsPopup"
            style="width: 32px; height: 32px; display: flex; align-items: center; justify-content: center; border-radius: 50%; background-color: #F3F4F6;"
          >
            <text style="font-size: 16px; color: #6B7280;">×</text>
          </view>
        </view>

        <!-- Popup Content -->
        <view>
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

              <view style="height: 1px; background-color: #E5E7EB; margin: 8px 0;"></view>

              <view 
                style="padding: 8px 0; display: flex; justify-content: space-between; align-items: center;"
              >
                <text style="font-size: 14px; font-weight: 500; color: #374151;">AP模式</text>
                <switch 
                  :checked="apMode" 
                  color="#3B82F6"
                  @change="toggleAPMode"
                />
              </view>
            </view>

            <!-- Max Run Time Setting -->
            <view style="margin-top: 24px; background-color: #F9FAFB; border-radius: 12px; padding: 16px;">
              <text style="font-size: 14px; font-weight: 500; color: #374151; margin-bottom: 16px; display: block;">最大运行时间</text>
              <view style="display: flex; align-items: center; margin-bottom: 16px;">
                <view 
                  @click="decreaseRunTime"
                  style="width: 40px; height: 40px; display: flex; align-items: center; justify-content: center; font-size: 24px; font-weight: 600; margin-right: 8px; color: #3B82F6;"
                >
                  -
                </view>
                <view style="flex: 1; text-align: center;">
                  <text style="font-size: 18px; font-weight: 600; color: #3B82F6;">{{ maxRunTime }}</text>
                  <text style="font-size: 12px; color: #6B7280; display: block;">分钟</text>
                </view>
                <view 
                  @click="increaseRunTime"
                  style="width: 40px; height: 40px; display: flex; align-items: center; justify-content: center; font-size: 24px; font-weight: 600; margin-left: 8px; color: #3B82F6;"
                >
                  +
                </view>
              </view>
              <view style="display: flex; justify-content: space-between;">
                <text style="font-size: 12px; color: #9CA3AF;">1分钟</text>
                <text style="font-size: 12px; color: #9CA3AF;">120分钟</text>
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
    </view>

    <!-- Main Controls -->
    <view style="flex: 1; padding: 24px 16px; margin-top: -20px; position: relative; z-index: 20;">
      <view style="background-color: #FFFFFF; border-radius: 16px; padding: 0; overflow: hidden;">
        <!-- Tabs -->
        <view style="display: grid; grid-template-columns: 1fr 1fr; border-bottom: 1px solid #F3F4F6;">
          <view 
            @click="activeTab = 'light'"
            style="height: 56px; display: flex; align-items: center; justify-content: center;"
            :style="activeTab === 'light' ? { borderBottom: '2px solid #3B82F6', color: '#3B82F6' } : { color: '#9CA3AF' }"
          >
            <text style="font-size: 16px; font-weight: 500;">灯光</text>
          </view>
          <view 
            @click="activeTab = 'windmill'"
            style="height: 56px; display: flex; align-items: center; justify-content: center;"
            :style="activeTab === 'windmill' ? { borderBottom: '2px solid #3B82F6', color: '#3B82F6' } : { color: '#9CA3AF' }"
          >
            <text style="font-size: 16px; font-weight: 500;">风车</text>
          </view>
        </view>

        <!-- Light Tab Content -->
        <view v-if="activeTab === 'light'" style="padding: 24px;">
          <view style="display: flex; justify-content: space-between; align-items: center; margin-bottom: 32px;">
            <view style="display: flex; align-items: center;">
              <view :style="connectedDevice && lightOn ? { backgroundColor: '#FEF3C7', width: '40px', height: '40px', borderRadius: '50%', display: 'flex', alignItems: 'center', justifyContent: 'center' } : { backgroundColor: '#F3F4F6', width: '40px', height: '40px', borderRadius: '50%', display: 'flex', alignItems: 'center', justifyContent: 'center' }">
                <image src="/static/light.png" style="width: 28px; height: 28px; object-fit: contain;" />
              </view>
              <view style="margin-left: 12px;">
                <text style="font-size: 16px; font-weight: 500; color: #111827;">灯开关</text>
              </view>
            </view>
            <switch 
              :checked="connectedDevice ? lightOn : false" 
              @change="toggleLight"
              :disabled="!connectedDevice"
              color="#3B82F6"
            />
          </view>

          <view>
            <view style="display: flex; justify-content: space-between; align-items: center; margin-bottom: 16px;">
              <text style="font-size: 14px; font-weight: 500; color: #13464eff;">亮度</text>
              <text style="font-size: 14px; font-weight: 600; color: #f03b44ff;">{{ connectedDevice && lightOn ? brightness : 0 }}%</text>
            </view>
            <view style="display: flex; align-items: center;">
              <view 
                @click="decreaseBrightness"
                :style="!connectedDevice || !lightOn || brightness <= 1 ? { color: '#9CA3AF' } : { color: '#3B82F6' }"
                :disabled="!connectedDevice"
                style="width: 40px; height: 40px; display: flex; align-items: center; justify-content: center; font-size: 24px; font-weight: 600; margin-right: 8px;"
              >
                -
              </view>
              <view style="flex: 1; position: relative; height: 20px; display: flex; align-items: center;">
              <!-- Custom track -->
              <view style="position: absolute; top: 50%; left: 0; right: 0; height: 8px; background-color: #E5E7EB; border-radius: 4px; transform: translateY(-50%);"></view>
              <view :style="{ position: 'absolute', top: '50%', left: '0', width: connectedDevice && lightOn ? (brightness + '%') : '0%', height: '8px', backgroundColor: 'rgb(64, 93, 237)', borderRadius: '4px', transform: 'translateY(-50%)' }"></view>
              <!-- Slider with transparent track -->
              <slider 
                :value="connectedDevice && lightOn ? brightness : 0" 
                :min="connectedDevice && lightOn ? 1 : 0" 
                :max="100" 
                :step="1" 
                :disabled="!connectedDevice || !lightOn"
                @changing="(e) => { brightness = Math.max(1, e.detail.value); this.sendControlCommand('l', 'b', brightness); }"
                @change="(e) => { brightness = Math.max(1, e.detail.value); this.sendControlCommand('l', 'b', brightness); }"
                activeColor="transparent"
                backgroundColor="transparent"
                block-size="20"
                block-color="#a8a4a9ff"
                style="width: 100%; height: 100%; position: relative; z-index: 10; margin: 0; padding: 0;"
              />
            </view>
              <view 
                @click="increaseBrightness"
                :style="!connectedDevice || !lightOn || brightness >= 100 ? { color: '#9CA3AF' } : { color: '#3B82F6' }"
                :disabled="!connectedDevice"
                style="width: 40px; height: 40px; display: flex; align-items: center; justify-content: center; font-size: 24px; font-weight: 600; margin-left: 8px;"
              >
                +
              </view>
            </view>
            <view style="display: flex; justify-content: space-between; margin-top: 8px;">
              <text style="font-size: 12px; color: #9CA3AF;">暗</text>
              <text style="font-size: 12px; color: #9CA3AF;">亮</text>
            </view>
          </view>
        </view>

        <!-- Windmill Tab Content -->
        <view v-else-if="activeTab === 'windmill'" style="padding: 24px;">
          <view style="display: flex; justify-content: space-between; align-items: center; margin-bottom: 24px;">
            <view style="display: flex; align-items: center;">
              <view :style="connectedDevice && windmillOn ? { backgroundColor: '#DBEAFE', width: '40px', height: '40px', borderRadius: '50%', display: 'flex', alignItems: 'center', justifyContent: 'center' } : { backgroundColor: '#F3F4F6', width: '40px', height: '40px', borderRadius: '50%', display: 'flex', alignItems: 'center', justifyContent: 'center' }">
                <image src="/static/wind-w.png" style="width: 28px; height: 28px; object-fit: contain;" :class="connectedDevice && windmillOn ? 'animate-spin' : ''" />
              </view>
              <view style="margin-left: 12px;">
                <text style="font-size: 16px; font-weight: 500; color: #111827;">风车开关</text>
              </view>
            </view>
            <switch 
              :checked="connectedDevice ? windmillOn : false" 
              @change="toggleWindmill"
              :disabled="!connectedDevice"
              color="#3B82F6"
            />
          </view>

          <!-- Direction Toggle -->
          <view style="background-color: #F9FAFB; padding: 4px; border-radius: 8px; display: flex; margin-bottom: 24px;">
            <button
              @click="setDirection('cw')"
              :disabled="!windmillOn || !connectedDevice"
              style="flex: 1; display: flex; align-items: center; justify-content: center; padding: 8px; border-radius: 6px; font-size: 14px; font-weight: 500;"
              :style="direction === 'cw' ? { backgroundColor: '#FFFFFF', color: '#3B82F6' } : { color: '#6B7280' }"
            >
              <text style="margin-right: 8px;">↻</text>
              <text>顺时针</text>
            </button>
            <button
              @click="setDirection('ccw')"
              :disabled="!windmillOn || !connectedDevice"
              style="flex: 1; display: flex; align-items: center; justify-content: center; padding: 8px; border-radius: 6px; font-size: 14px; font-weight: 500;"
              :style="direction === 'ccw' ? { backgroundColor: '#FFFFFF', color: '#3B82F6' } : { color: '#6B7280' }"
            >
              <text style="margin-right: 8px;">↺</text>
              <text>逆时针</text>
            </button>
          </view>

          <!-- Speed Slider -->
          <view>
            <view style="display: flex; justify-content: space-between; align-items: center; margin-bottom: 16px;">
              <text style="font-size: 14px; font-weight: 500; color: #374151;">转速</text>
              <text style="font-size: 14px; font-weight: 600; color: #3B82F6;">{{ connectedDevice && windmillOn ? speed : 0 }}%</text>
            </view>
            <view style="display: flex; align-items: center;">
              <view 
              @click="decreaseSpeed"
              :style="!windmillOn || speed <= 1 || !connectedDevice ? { color: '#9CA3AF' } : { color: '#3B82F6' }"
              :disabled="!windmillOn || !connectedDevice"
              style="width: 40px; height: 40px; display: flex; align-items: center; justify-content: center; font-size: 24px; font-weight: 600; margin-right: 8px;"
            >
              -
            </view>
            <view style="flex: 1; position: relative; height: 20px; display: flex; align-items: center;">
              <!-- Custom track -->
              <view style="position: absolute; top: 50%; left: 0; right: 0; height: 8px; background-color: #E5E7EB; border-radius: 4px; transform: translateY(-50%);"></view>
              <view :style="{ position: 'absolute', top: '50%', left: '0', width: connectedDevice && windmillOn ? (speed + '%') : '0%', height: '8px', backgroundColor: 'rgb(64, 93, 237)', borderRadius: '4px', transform: 'translateY(-50%)' }"></view>
              <!-- Slider with transparent track -->
              <slider 
                :value="connectedDevice && windmillOn ? speed : 0" 
                :min="connectedDevice && windmillOn ? 1 : 0" 
                :max="100" 
                :step="1" 
                :disabled="!windmillOn || !connectedDevice"
                @changing="(e) => { speed = Math.max(1, e.detail.value); this.sendControlCommand('w', 's', speed); }"
                @change="(e) => { speed = Math.max(1, e.detail.value); this.sendControlCommand('w', 's', speed); }"
                activeColor="transparent"
                backgroundColor="transparent"
                block-size="20"
                block-color="rgb(237, 231, 240)"
                style="width: 100%; height: 100%; position: relative; z-index: 10; margin: 0; padding: 0;"
              />
            </view>
            <view 
              @click="increaseSpeed"
              :style="!windmillOn || speed >= 100 || !connectedDevice ? { color: '#9CA3AF' } : { color: '#3B82F6' }"
              :disabled="!windmillOn || !connectedDevice"
              style="width: 40px; height: 40px; display: flex; align-items: center; justify-content: center; font-size: 24px; font-weight: 600; margin-left: 8px;"
            >
              +
            </view>
            </view>
            <view style="display: flex; justify-content: space-between; margin-top: 8px;">
              <text style="font-size: 12px; color: #9CA3AF;">慢</text>
              <text style="font-size: 12px; color: #9CA3AF;">快</text>
            </view>
          </view>
        </view>
      </view>
    </view>
  </view>
</template>

<script>
import WindmillVisual from '../../components/WindmillVisual.vue';

export default {
  components: {
    WindmillVisual
  },
  data() {
    return {
      // Light Control
      lightOn: false,
      brightness: 0,
      
      // Windmill Control
      windmillOn: false,
      speed: 0,
      direction: 'cw', // clockwise or counter-clockwise
      
      // Device Settings
      maxRunTime: 10,
      apMode: false,
      
      // Tab Control
      activeTab: 'light',
      
      // Menu Control
      menuVisible: false,
      
      // Dialog Control
      dialogVisible: false,
      dialogTitle: '',
      activeDialog: '',
      
      // Popup Control
      connectionPopupVisible: false,
      settingsPopupVisible: false,
      
      // Device Actions Control
      selectedDevice: null,
      
      // Bluetooth Control
      bluetoothStatus: '未初始化',
      isSearching: false,
      devices: [],
      searchTask: null,
      connectedDevice: null,
      connectedDeviceId: '',
      serviceId: '',
      characteristicId: '',
      receivedData: [],
      sentData: [],
      sendData: '',
      receiveScrollTop: 0,
      sendScrollTop: 0,
      // 硬件的BLE配置
      BLE_SERVICE_UUID: '19B10000-E8F2-537E-4F6C-D104768A1214',
      BLE_CHARACTERISTIC_UUID: '19B10001-E8F2-537E-4F6C-D104768A1214',
      // 自动重连配置
      autoReconnect: true, // 是否启用自动重连
      reconnectInterval: 3000, // 重连间隔(ms)
      maxReconnectAttempts: 5, // 最大重连次数
      currentReconnectAttempt: 0, // 当前重连次数
      reconnectTimer: null, // 重连计时器
      lastConnectedDevice: null, // 最后连接的设备信息
      // 连接超时配置
      connectionTimeout: 5000, // 连接超时时间(ms)
      connectionTimer: null, // 连接超时计时器
      // 数据发送确认
      sendingData: false, // 是否正在发送数据
      messageQueue: [], // 消息队列
      maxSendAttempts: 3, // 最大发送重试次数
      // 连接状态枚举
      connectionStates: {
        IDLE: '未连接',
        CONNECTING: '连接中',
        CONNECTED: '已连接',
        DISCONNECTED: '已断开',
        RECONNECTING: '重连中',
        FAILED: '连接失败'
      },
      currentConnectionState: 'IDLE' // 当前连接状态
    };
  },
  onLoad() {
    this.initBluetooth();
    // 加载保存的设备信息并尝试自动连接
    this.loadConnectedDevice();
  },
  onUnload() {
    this.stopSearch();
    this.disconnectDevice(false); // false表示不自动重连
    this.clearAllTimers();
    uni.closeBluetoothAdapter();
  },
  onHide() {
    // 页面隐藏时暂停重连
    this.clearReconnectTimer();
  },
  onShow() {
    // 页面显示时恢复重连
    if (this.autoReconnect && this.lastConnectedDevice && !this.connectedDevice) {
      this.startReconnect();
    }
  },
  methods: {
    // Brightness Control Methods
    decreaseBrightness() {
      if (this.lightOn && this.brightness > 1) {
        this.brightness--;
        this.sendControlCommand('l', 'b', this.brightness);
      }
    },
    increaseBrightness() {
      if (this.lightOn && this.brightness < 100) {
        this.brightness++;
        this.sendControlCommand('l', 'b', this.brightness);
      }
    },
    
    // Speed Control Methods
    decreaseSpeed() {
      if (this.windmillOn && this.speed > 1) {
        this.speed--;
        this.sendControlCommand('w', 's', this.speed);
      }
    },
    increaseSpeed() {
      if (this.windmillOn && this.speed < 100) {
        this.speed++;
        this.sendControlCommand('w', 's', this.speed);
      }
    },
    
    // Send control command to device
    sendControlCommand(target, action, value) {
      if (!this.connectedDeviceId || !this.serviceId || !this.characteristicId) {
        return;
      }
      
      // Use simplified format for communication
      const command = {
        c: 'c',
        t: target,
        a: action,
        v: value
      };
      
      const commandString = JSON.stringify(command);
      const buffer = this.stringToArrayBuffer(commandString);
      
      uni.writeBLECharacteristicValue({
        deviceId: this.connectedDeviceId,
        serviceId: this.serviceId,
        characteristicId: this.characteristicId,
        value: buffer,
        success: (res) => {
          console.log('发送控制命令成功', command);
        },
        fail: (err) => {
          console.log('发送控制命令失败', err);
        }
      });
    },
    
    // Send status query command
    sendStatusQuery() {
      if (!this.connectedDeviceId || !this.serviceId || !this.characteristicId) {
        return;
      }
      
      // Use simplified format for communication
      const command = {
        c: 's'
      };
      
      const commandString = JSON.stringify(command);
      const buffer = this.stringToArrayBuffer(commandString);
      
      uni.writeBLECharacteristicValue({
        deviceId: this.connectedDeviceId,
        serviceId: this.serviceId,
        characteristicId: this.characteristicId,
        value: buffer,
        success: (res) => {
          console.log('发送状态查询命令成功');
        },
        fail: (err) => {
          console.log('发送状态查询命令失败', err);
        }
      });
    },
    
    // Toggle light on/off
    toggleLight() {
      this.lightOn = !this.lightOn;
      this.sendControlCommand('l', this.lightOn ? 'o' : 'f', this.lightOn);
    },
    
    // Toggle windmill on/off
    toggleWindmill() {
      this.windmillOn = !this.windmillOn;
      this.sendControlCommand('w', this.windmillOn ? 'o' : 'f', this.windmillOn);
    },
    
    // Set windmill direction
    setDirection(dir) {
      this.direction = dir;
      this.sendControlCommand('w', 'd', dir === 'cw');
    },
    
    // Toggle AP mode
    toggleAPMode(e) {
      const apMode = e.detail.value;
      this.sendControlCommand('p', apMode ? 'o' : 'f', apMode);
    },
    
    // Decrease max run time
    decreaseRunTime() {
      if (this.maxRunTime > 1) {
        this.maxRunTime--;
        this.sendControlCommand('a', 'r', this.maxRunTime);
      }
    },
    
    // Increase max run time
    increaseRunTime() {
      if (this.maxRunTime < 120) {
        this.maxRunTime++;
        this.sendControlCommand('a', 'r', this.maxRunTime);
      }
    },
    
    // Handle device click event
    handleDeviceClick(device) {
      if (device.connecting) {
        // 设备正在连接中，不执行任何操作
        return;
      } else if (device.connected) {
        // 设备已连接，显示设备操作界面
        this.showDeviceActions(device);
      } else {
        // 设备未连接，开始连接
        this.connectToDevice(device);
      }
    },
    
    // Show device actions (disconnect, delete)
    showDeviceActions(device) {
      this.selectedDevice = device;
      // 这里可以添加逻辑来显示设备操作界面
    },
    
    // Menu Control Methods
    toggleMenu() {
      this.menuVisible = !this.menuVisible;
    },
    
    openSoftwareInfo() {
      this.dialogTitle = '软件信息';
      this.activeDialog = 'software';
      this.dialogVisible = true;
      this.menuVisible = false;
    },
    
    openDeviceConnection() {
      this.menuVisible = false;
      this.connectionPopupVisible = true;
    },
    
    openDeviceSettings() {
      this.menuVisible = false;
      this.settingsPopupVisible = true;
    },
    
    closeDialog() {
      this.dialogVisible = false;
    },
    
    closeConnectionPopup() {
      this.connectionPopupVisible = false;
    },
    
    closeSettingsPopup() {
      this.settingsPopupVisible = false;
    },
    
    // Bluetooth Methods
    // 初始化蓝牙
    initBluetooth() {
      uni.openBluetoothAdapter({
        success: (res) => {
          console.log('蓝牙适配器初始化成功', res)
          this.bluetoothStatus = '蓝牙已开启'
          this.getBluetoothAdapterState()
        },
        fail: (err) => {
          console.log('蓝牙适配器初始化失败', err)
          this.bluetoothStatus = '蓝牙初始化失败，请开启蓝牙'
          uni.showModal({
            title: '提示',
            content: '请开启蓝牙并重新进入应用',
            showCancel: false
          })
        }
      })
    },
    
    // 获取蓝牙适配器状态
    getBluetoothAdapterState() {
      uni.getBluetoothAdapterState({
        success: (res) => {
          console.log('蓝牙适配器状态', res)
          if (!res.available) {
            this.bluetoothStatus = '蓝牙不可用'
            return
          }
          
          // 监听蓝牙设备发现事件
          uni.onBluetoothDeviceFound((res) => {
            this.onDeviceFound(res)
          })
          
          // 监听蓝牙连接状态变化事件
          uni.onBLEConnectionStateChange((res) => {
            this.onBLEConnectionStateChange(res)
          })
        }
      })
    },
    
    // 监听蓝牙连接状态变化
    onBLEConnectionStateChange(res) {
      console.log('蓝牙连接状态变化', res)
      
      // 只有当变化的是当前连接的设备时才处理
      if (res.deviceId === this.connectedDeviceId) {
        if (!res.connected) {
          // 设备断开连接
          console.log('设备断开连接', res.deviceId)
          this.disconnectDevice(true) // 自动重连
        }
      }
    },
    
    // 开始搜索蓝牙设备
    startSearch() {
      if (this.isSearching || this.connectedDevice) return
      
      this.devices = []
      this.isSearching = true
      this.bluetoothStatus = '正在搜索蓝牙设备...'
      
      uni.startBluetoothDevicesDiscovery({
        success: (res) => {
          console.log('开始搜索蓝牙设备', res)
          // 10秒后自动停止搜索
          this.searchTask = setTimeout(() => {
            this.stopSearch()
          }, 10000)
        },
        fail: (err) => {
          console.log('搜索蓝牙设备失败', err)
          this.bluetoothStatus = '搜索失败: ' + err.errMsg
          this.isSearching = false
        }
      })
    },
    
    // 停止搜索蓝牙设备
    stopSearch() {
      if (!this.isSearching) return
      
      uni.stopBluetoothDevicesDiscovery({
        success: (res) => {
          console.log('停止搜索蓝牙设备', res)
          this.isSearching = false
          this.bluetoothStatus = '搜索已停止，共发现 ' + this.devices.length + ' 个设备'
        },
        fail: (err) => {
          console.log('停止搜索失败', err)
        }
      })
      
      if (this.searchTask) {
        clearTimeout(this.searchTask)
        this.searchTask = null
      }
    },
    
    // 发现蓝牙设备时的处理
    onDeviceFound(res) {
      console.log('发现新设备', res)
      const newDevices = res.devices
      
      newDevices.forEach(device => {
        // 过滤掉重复设备
        const isExist = this.devices.some(item => item.deviceId === device.deviceId)
        if (!isExist) {
          this.devices.push(device)
        }
      })
    },
    
    // 连接到蓝牙设备
    connectToDevice(device) {
      if (!device || this.connectedDevice) return
      
      // 标记设备为连接中
      device.connecting = true
      
      // 检查设备是否在devices数组中，如果不在则添加
      const isDeviceInList = this.devices.some(item => item.deviceId === device.deviceId)
      if (!isDeviceInList) {
        this.devices.push(device)
      }
      
      this.clearConnectionTimer()
      this.bluetoothStatus = '正在连接到 ' + (device.name || '未知设备')
      this.currentConnectionState = this.connectionStates.CONNECTING
      this.stopSearch()
      
      // 设置连接超时计时器
      this.connectionTimer = setTimeout(() => {
        this.bluetoothStatus = '连接超时'
        this.currentConnectionState = this.connectionStates.FAILED
        device.connecting = false
        uni.closeBLEConnection({
          deviceId: device.deviceId,
          fail: () => {}
        })
      }, this.connectionTimeout)
      
      uni.createBLEConnection({
        deviceId: device.deviceId,
        success: (res) => {
          this.clearConnectionTimer()
          console.log('连接蓝牙设备成功', res)
          this.connectedDevice = device
          this.connectedDeviceId = device.deviceId
          this.lastConnectedDevice = device // 保存最后连接的设备
          
          // 保存设备信息到本地存储
          this.saveConnectedDevice(device)
          
          this.bluetoothStatus = '已连接到 ' + (device.name || '未知设备')
          this.currentConnectionState = this.connectionStates.CONNECTED
          this.currentReconnectAttempt = 0 // 重置重连计数
          this.clearReconnectTimer() // 清除重连计时器
          
          // 标记设备为已连接
          device.connecting = false
          device.connected = true
          
          // 获取设备的服务
          this.getBLEServices()
        },
        fail: (err) => {
          this.clearConnectionTimer()
          console.log('连接蓝牙设备失败', err)
          this.bluetoothStatus = '连接失败: ' + err.errMsg
          this.currentConnectionState = this.connectionStates.FAILED
          device.connecting = false
        }
      })
    },
    
    // 保存连接的设备信息到本地存储
    saveConnectedDevice(device) {
      try {
        uni.setStorageSync('lastConnectedDevice', device)
        console.log('设备信息保存成功', device)
      } catch (error) {
        console.log('保存设备信息失败', error)
      }
    },
    
    // 从本地存储加载连接的设备信息
    loadConnectedDevice() {
      try {
        const device = uni.getStorageSync('lastConnectedDevice')
        if (device) {
          console.log('加载保存的设备信息成功', device)
          this.lastConnectedDevice = device
          return device
        }
      } catch (error) {
        console.log('加载设备信息失败', error)
      }
      return null
    },
    
    // 获取蓝牙设备的服务
    getBLEServices() {
      uni.getBLEDeviceServices({
        deviceId: this.connectedDeviceId,
        success: (res) => {
          console.log('获取蓝牙设备服务成功', res)
          // 查找指定UUID的服务
          const targetService = res.services.find(service => 
            service.uuid.toUpperCase() === this.BLE_SERVICE_UUID.toUpperCase()
          )
          
          if (targetService) {
            this.serviceId = targetService.uuid
            this.getBLECharacteristics()
          } else {
            this.bluetoothStatus = '未找到指定的服务UUID'
            console.log('服务列表:', res.services)
            // 尝试重新获取服务（重试一次）
            setTimeout(() => {
              this.getBLEServices()
            }, 1000)
          }
        },
        fail: (err) => {
          console.log('获取蓝牙设备服务失败', err)
          this.bluetoothStatus = '获取服务失败: ' + err.errMsg
          // 尝试重新获取服务（重试一次）
          setTimeout(() => {
            this.getBLEServices()
          }, 1000)
        }
      })
    },
    
    // 获取蓝牙设备服务的特征值
    getBLECharacteristics() {
      uni.getBLEDeviceCharacteristics({
        deviceId: this.connectedDeviceId,
        serviceId: this.serviceId,
        success: (res) => {
          console.log('获取蓝牙设备特征值成功', res)
          // 查找指定UUID的特征值
          const targetChar = res.characteristics.find(char => 
            char.uuid.toUpperCase() === this.BLE_CHARACTERISTIC_UUID.toUpperCase()
          )
          
          if (targetChar) {
            this.characteristicId = targetChar.uuid
            
            // 如果支持通知，开启通知
            if (targetChar.properties.notify) {
              this.notifyBLECharacteristicValueChange()
            }
            
            this.bluetoothStatus = '已连接，可发送和接收数据'
          } else {
            this.bluetoothStatus = '未找到可用的特征值'
            console.log('特征值列表:', res.characteristics)
            // 尝试重新获取特征值（重试一次）
            setTimeout(() => {
              this.getBLECharacteristics()
            }, 1000)
          }
        },
        fail: (err) => {
          console.log('获取蓝牙设备特征值失败', err)
          this.bluetoothStatus = '获取特征值失败: ' + err.errMsg
          // 尝试重新获取特征值（重试一次）
          setTimeout(() => {
            this.getBLECharacteristics()
          }, 1000)
        }
      })
    },
    
    // 开启特征值通知
    notifyBLECharacteristicValueChange() {
      uni.notifyBLECharacteristicValueChange({
        deviceId: this.connectedDeviceId,
        serviceId: this.serviceId,
        characteristicId: this.characteristicId,
        enable: true,
        success: (res) => {
          console.log('开启特征值通知成功', res)
          
          // 监听特征值变化
          uni.onBLECharacteristicValueChange((res) => {
            this.onCharacteristicValueChange(res)
          })
          
          // 发送状态查询命令，获取设备当前状态
          this.sendStatusQuery()
        },
        fail: (err) => {
          console.log('开启特征值通知失败', err)
          this.bluetoothStatus = '开启通知失败: ' + err.errMsg
        }
      })
    },
    
    // 接收特征值变化
    onCharacteristicValueChange(res) {
      console.log('特征值变化', res)
      // 将ArrayBuffer转换为字符串
      const receivedValue = this.arrayBufferToString(res.value)
      const time = new Date().toLocaleTimeString()
      
      this.receivedData.push({
        time: time,
        data: receivedValue
      })
      
      // 滚动到底部
      this.$nextTick(() => {
        this.receiveScrollTop = this.receivedData.length * 1000
      })
      
      // 解析接收到的数据
      try {
        console.log('接收到的原始数据:', receivedValue)
        // 尝试解析二进制格式数据
        const bytes = new Uint8Array(res.value)
        if (bytes.length === 8) {
          // 验证校验和
          let calculatedChecksum = 0
          for (let i = 0; i < 7; i++) {
            calculatedChecksum ^= bytes[i]
          }
          
          if (calculatedChecksum === bytes[7]) {
            // 解码布尔状态
            const windmillOn = (bytes[0] & 0x10) !== 0
            const lightOn = (bytes[0] & 0x20) !== 0
            const windmillDirection = (bytes[0] & 0x40) !== 0
            
            // 解码数值
            const windmillSpeed = bytes[1]
            const lightBrightness = bytes[2]
            const maxRunTime = (bytes[3] << 8) | bytes[4]
            const apMode = bytes[5] === 1
            
            // 更新设备状态
            this.updateDeviceStatus({
              windmillOn,
              lightOn,
              windmillSpeed,
              lightBrightness,
              windmillDirection,
              maxRunTime,
              apMode
            })
            console.log('更新设备状态成功（二进制格式）', {
              windmillOn,
              lightOn,
              windmillSpeed,
              lightBrightness,
              windmillDirection,
              maxRunTime,
              apMode
            })
          } else {
            console.log('校验和验证失败', { calculated: calculatedChecksum, received: bytes[7] })
          }
        } else {
          // 尝试解析JSON格式数据（兼容旧格式）
          // 清理数据，移除换行符和多余的空格
          const cleanedValue = receivedValue.replace(/\s+/g, ' ').trim()
          console.log('清理后的数据:', cleanedValue)
          const data = JSON.parse(cleanedValue)
          if (data.cmd === 'status' && data.data) {
            // 更新设备状态
            this.updateDeviceStatus(data.data)
            console.log('更新设备状态成功（JSON格式）', data.data)
          }
        }
      } catch (error) {
        console.log('解析数据失败', error)
        console.log('失败的数据:', receivedValue)
      }
    },
    
    // 更新设备状态
    updateDeviceStatus(data) {
      if (data.windmillOn !== undefined) {
        this.windmillOn = data.windmillOn
      }
      if (data.lightOn !== undefined) {
        this.lightOn = data.lightOn
      }
      if (data.windmillSpeed !== undefined) {
        this.speed = data.windmillSpeed
      }
      if (data.lightBrightness !== undefined) {
        this.brightness = data.lightBrightness
      }
      if (data.windmillDirection !== undefined) {
        this.direction = data.windmillDirection ? 'cw' : 'ccw'
      }
      if (data.maxRunTime !== undefined) {
        this.maxRunTime = data.maxRunTime
      }
      if (data.apMode !== undefined) {
        this.apMode = data.apMode
      }
    },
    
    // 发送数据到设备
    sendDataToDevice() {
      if (!this.sendData || !this.connectedDeviceId || !this.serviceId || !this.characteristicId) {
        uni.showToast({
          title: '请输入数据或检查连接',
          icon: 'none'
        })
        return
      }
      
      // 将数据添加到发送队列
      const dataToSend = this.sendData
      const time = new Date().toLocaleTimeString()
      this.sendData = '' // 清空输入框
      
      // 记录到发送队列
      this.messageQueue.push({
        data: dataToSend,
        time: time,
        sendAttempts: 0
      })
      
      // 如果当前没有在发送数据，开始发送队列中的数据
      if (!this.sendingData) {
        this.processMessageQueue()
      }
    },
    
    // 处理消息队列
    processMessageQueue() {
      if (this.messageQueue.length === 0) {
        this.sendingData = false
        return
      }
      
      this.sendingData = true
      const message = this.messageQueue[0]
      message.sendAttempts++
      
      // 将数据转换为ArrayBuffer
      const buffer = this.stringToArrayBuffer(message.data)
      
      uni.writeBLECharacteristicValue({
        deviceId: this.connectedDeviceId,
        serviceId: this.serviceId,
        characteristicId: this.characteristicId,
        value: buffer,
        success: (res) => {
          console.log('发送数据成功', res)
          // 记录发送的数据
          this.sentData.push({
            time: message.time,
            data: message.data
          })
          
          // 从队列中移除已发送成功的消息
          this.messageQueue.shift()
          
          // 滚动到底部
          this.$nextTick(() => {
            this.sendScrollTop = this.sentData.length * 1000
          })
          
          // 继续处理下一条消息
          this.processMessageQueue()
        },
        fail: (err) => {
          console.log('发送数据失败', err)
          
          // 检查是否超过最大重试次数
          if (message.sendAttempts >= this.maxSendAttempts) {
            // 记录发送失败的消息
            this.sentData.push({
              time: message.time,
              data: message.data,
              failed: true
            })
            
            // 从队列中移除
            this.messageQueue.shift()
            
            uni.showToast({
              title: '发送失败: ' + err.errMsg,
              icon: 'none'
            })
          } else {
            // 重试发送
            setTimeout(() => {
              this.processMessageQueue()
            }, 500)
            return
          }
          
          // 继续处理下一条消息
          this.processMessageQueue()
        }
      })
    },
    
    // 断开蓝牙设备连接
    disconnectDevice(autoReconnect = true) {
      if (!this.connectedDeviceId) return
      
      this.autoReconnect = autoReconnect // 设置是否自动重连
      
      uni.closeBLEConnection({
        deviceId: this.connectedDeviceId,
        success: (res) => {
          console.log('断开蓝牙设备连接成功', res)
        },
        fail: (err) => {
          console.log('断开蓝牙设备连接失败', err)
        }
      })
      
      // 重置设备的连接状态
      if (this.connectedDevice) {
        this.connectedDevice.connected = false
      }
      
      // 重置所有控制状态为默认值，确保重连时使用设备的最新状态
      this.windmillOn = false
      this.lightOn = false
      this.speed = 0
      this.brightness = 0
      this.direction = 'cw'
      this.maxRunTime = 10
      this.apMode = false
      
      this.connectedDevice = null
      this.connectedDeviceId = ''
      this.serviceId = ''
      this.characteristicId = ''
      this.receivedData = []
      this.sentData = []
      this.bluetoothStatus = '蓝牙已断开'
      this.currentConnectionState = this.connectionStates.DISCONNECTED
      this.selectedDevice = null // 重置选中设备状态
      
      if (autoReconnect && this.lastConnectedDevice) {
        // 延迟一段时间后开始重连
        setTimeout(() => {
          this.startReconnect()
        }, this.reconnectInterval)
      } else {
        this.clearReconnectTimer()
        this.lastConnectedDevice = null // 清除最后连接的设备
      }
    },
    
    // 删除设备（不自动重连）
    deleteDevice() {
      this.disconnectDevice(false)
      uni.showToast({
        title: '设备已删除',
        icon: 'success'
      })
    },
    
    // ArrayBuffer转字符串
    arrayBufferToString(buffer) {
      let result = ''
      const bytes = new Uint8Array(buffer)
      for (let i = 0; i < bytes.byteLength; i++) {
        result += String.fromCharCode(bytes[i])
      }
      return result
    },
    
    // 字符串转ArrayBuffer
    stringToArrayBuffer(str) {
      const buffer = new ArrayBuffer(str.length)
      const view = new Uint8Array(buffer)
      for (let i = 0; i < str.length; i++) {
        view[i] = str.charCodeAt(i)
      }
      return buffer
    },
    
    // 清理所有计时器
    clearAllTimers() {
      this.clearReconnectTimer()
      this.clearConnectionTimer()
      if (this.searchTask) {
        clearTimeout(this.searchTask)
        this.searchTask = null
      }
    },
    
    // 清理重连计时器
    clearReconnectTimer() {
      if (this.reconnectTimer) {
        clearTimeout(this.reconnectTimer)
        this.reconnectTimer = null
      }
    },
    
    // 清理连接超时计时器
    clearConnectionTimer() {
      if (this.connectionTimer) {
        clearTimeout(this.connectionTimer)
        this.connectionTimer = null
      }
    },
    
    // 获取连接状态对应的CSS类
    getConnectionStatusClass() {
      if (this.currentConnectionState === this.connectionStates.CONNECTED) {
        return 'connected'
      } else if (this.currentConnectionState === this.connectionStates.CONNECTING || 
              this.currentConnectionState === this.connectionStates.RECONNECTING) {
        return 'connecting'
      } else {
        return 'disconnected'
      }
    },
    
    // 开始重连
    startReconnect() {
      if (!this.autoReconnect || !this.lastConnectedDevice) return
      
      this.clearReconnectTimer()
      this.currentReconnectAttempt = 0
      this.reconnect()
    },
    
    // 重连
    reconnect() {
      if (!this.autoReconnect || !this.lastConnectedDevice || this.connectedDevice) {
        return
      }
      
      this.currentReconnectAttempt++
      if (this.currentReconnectAttempt > this.maxReconnectAttempts) {
        this.bluetoothStatus = `重连失败，已尝试${this.maxReconnectAttempts}次`
        this.currentConnectionState = this.connectionStates.FAILED
        return
      }
      
      this.bluetoothStatus = `正在重连... (${this.currentReconnectAttempt}/${this.maxReconnectAttempts})`
      this.currentConnectionState = this.connectionStates.RECONNECTING
      
      // 尝试重连
      this.connectToDevice(this.lastConnectedDevice)
      
      // 设置下一次重连计时器
      this.reconnectTimer = setTimeout(() => {
        this.reconnect()
      }, this.reconnectInterval)
    }
  }
};
</script>

<style>
/* Global animation for windmill */
@keyframes spin {
  from {
    transform: rotate(0deg);
  }
  to {
    transform: rotate(360deg);
  }
}

.animate-spin {
  animation: spin 1s linear infinite;
}

/* Connection status indicator */
.connection-status-indicator {
  display: inline-block;
  width: 12px;
  height: 12px;
  border-radius: 50%;
}

.connection-status-indicator.connected {
  background-color: #10B981;
  box-shadow: 0 0 8px #10B981;
}



.connection-status-indicator.connecting {
  background-color: #F59E0B;
  box-shadow: 0 0 8px #F59E0B;
  animation: pulse 1s infinite;
}

.connection-status-indicator.disconnected {
  background-color: #EF4444;
}

@keyframes pulse {
  0% {
    transform: scale(1);
  }
  50% {
    transform: scale(1.2);
  }
  100% {
    transform: scale(1);
  }
}
</style>