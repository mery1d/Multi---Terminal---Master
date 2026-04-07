#ifndef PIR_CALLBACKS_H
#define PIR_CALLBACKS_H

#include <../include/Log/LogUtil.h>
#include <../include/Hardware/PirSensor.h>
#include <../include/Hardware/IPS240.h>
#include <../include/Hardware/Buzzer.h>
#include <../include/Hardware/SmartTemperatureController.h>

// 外部对象声明
extern PirSensor pir;
extern IPS240 IPS;
extern Buzzer buzzer;
extern SmartTemperatureController smartTempController;
extern DHT11Sensor environmentDHT11;
extern DHT11Sensor stoveDHT11;

/* ===================== PIR人体检测回调函数 ===================== */

// 检测到人体进入
void onHumanEnter() {
    LOG_INFO_MODULE("PIR", "检测到人体进入");
    
    // 播放欢迎提示音
    buzzer.playSound(BUZZER_SOUND_CONFIRM);
    
    // 如果系统已开启但温度较低，适当提高温度
    if (smartTempController.isPowerOn()) {
        int currentTemp = smartTempController.getTargetTemperature();
        if (currentTemp < 22) {
            smartTempController.setTargetTemperature(22);
            LOG_INFO_MODULE("PIR", "人体进入，提高温度至22°C");
        }
    }
    
    // 点亮屏幕（如果已熄灭）
    IPS.setBrightness(15);
    
    // 更新屏幕显示，确保显示最新状态
    if (environmentDHT11.isValid()) {
        IPS.updateTemperature((int)environmentDHT11.getTemperature());
        IPS.updateHumidity((int)environmentDHT11.getHumidity());
    }
    
    if (stoveDHT11.isValid()) {
        int currentStoveTemp = (int)stoveDHT11.getTemperature();
        int currentTargetTemp = smartTempController.getTargetTemperature();
        IPS.updateSTOVEtemperature(currentStoveTemp, currentTargetTemp);
    }
    
    IPS.updateSTOVEStatus(smartTempController.isPowerOn());
    IPS.updateSTOVEMode(smartTempController.getCurrentMode());
}

// 检测到人体离开
void onHumanLeave() {
    LOG_INFO_MODULE("PIR", "检测到人体离开");
    
    // 播放离开提示音
    buzzer.playSound(BUZZER_SOUND_CONFIRM);
    
    // 人体离开后进入节能模式
    if (smartTempController.isPowerOn()) {
        smartTempController.setMode(SMART_MODE_ECO);
        LOG_INFO_MODULE("PIR", "人体离开，切换到ECO节能模式");
        
        // 降低目标温度
        smartTempController.setTargetTemperature(18);
        LOG_INFO_MODULE("PIR", "人体离开，降低温度至18°C");
    }
    
    // 降低屏幕亮度（节能）
    IPS.setBrightness(5);
    
    // 更新屏幕显示
    if (environmentDHT11.isValid()) {
        IPS.updateTemperature((int)environmentDHT11.getTemperature());
        IPS.updateHumidity((int)environmentDHT11.getHumidity());
    }
    
    if (stoveDHT11.isValid()) {
        int currentStoveTemp = (int)stoveDHT11.getTemperature();
        int currentTargetTemp = smartTempController.getTargetTemperature();
        IPS.updateSTOVEtemperature(currentStoveTemp, currentTargetTemp);
    }
    
    IPS.updateSTOVEMode(SMART_MODE_ECO);
}

#endif // PIR_CALLBACKS_H
