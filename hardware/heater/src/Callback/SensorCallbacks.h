#ifndef SENSOR_CALLBACKS_H
#define SENSOR_CALLBACKS_H

#include <../include/Log/LogUtil.h>
#include <../include/Hardware/GasSensor.h>
#include <../include/Hardware/IPS240.h>
#include <../include/Hardware/Buzzer.h>

// 外部对象声明
extern IPS240 IPS;
extern Buzzer buzzer;

/* ================== 传感器回调函数 ================== */

// 外部对象声明
extern DHT11Sensor environmentDHT11;
extern DHT11Sensor stoveDHT11;
extern SmartTemperatureController smartTempController;

// 烟雾传感器事件回调
void onGasEvent(GasSensorEvent event, float voltage, bool isDetectedByDO) {
    if (event == GAS_EVENT_DETECTED) {
        IPS.showWarning("烟雾/气体检测！请检查设备安全");
        buzzer.playSound(BUZZER_SOUND_GAS_LEAK, 10); // 连续播放气体泄漏警报
        LOG_WARN("烟雾/气体传感器检测到危险！电压: %.2fV", voltage);
        
    } else if (event == GAS_EVENT_CLEARED) {
        // 恢复主界面并立即更新最新数据
        buzzer.stop(); // 停止警报
        
        // 显示主界面
        IPS.showMainScreen(); 
        
        // 立即获取并显示最新的传感器数据
        if (environmentDHT11.isValid()) {
            IPS.updateTemperature((int)environmentDHT11.getTemperature());
            IPS.updateHumidity((int)environmentDHT11.getHumidity());
        }
        
        if (stoveDHT11.isValid()) {
            IPS.updateSTOVEtemperature((int)stoveDHT11.getTemperature(), smartTempController.getTargetTemperature());
        }
        
        // 更新炉子状态和模式
        IPS.updateSTOVEStatus(smartTempController.isPowerOn());
        IPS.updateSTOVEMode(smartTempController.getCurrentMode());
        
        LOG_INFO("烟雾/气体已清除，系统恢复正常并刷新界面");
    }
}

#endif