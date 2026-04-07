#ifndef IR_CALLBACKS_H
#define IR_CALLBACKS_H

#include <../include/Log/LogUtil.h>
#include <../include/Hardware/IRCtrl.h>
#include <../include/Hardware/HeatingVentilation.h>
#include <../include/Hardware/IPS240.h>
#include <../include/Hardware/SmartTemperatureController.h>
#include <../include/Hardware/Buzzer.h>

// 外部对象声明
extern IPS240 IPS;
extern HeatingVentilation hvac;
extern SmartTemperatureController smartTempController;
extern Buzzer buzzer;

/* ================== IR遥控器回调函数 ================== */

// 数字键回调函数 - 快速设置温度 (16-25°C)
void on0() {
    smartTempController.setTargetTemperature(20);  // 20°C
    buzzer.playSound(BUZZER_SOUND_CONFIRM); // 确认提示音
    LOG_INFO("IR遥控: 设置温度 20°C");
}

void on1() {
    smartTempController.setTargetTemperature(16);  // 16°C (最低)
    buzzer.playSound(BUZZER_SOUND_CONFIRM); // 确认提示音
    LOG_INFO("IR遥控: 设置温度 16°C");
}

void on2() {
    smartTempController.setTargetTemperature(17);  // 17°C
    buzzer.playSound(BUZZER_SOUND_CONFIRM); // 确认提示音
    LOG_INFO("IR遥控: 设置温度 17°C");
}

void on3() {
    smartTempController.setTargetTemperature(18);  // 18°C
    buzzer.playSound(BUZZER_SOUND_CONFIRM); // 确认提示音
    LOG_INFO("IR遥控: 设置温度 18°C");
}

void on4() {
    smartTempController.setTargetTemperature(19);  // 19°C
    buzzer.playSound(BUZZER_SOUND_CONFIRM); // 确认提示音
    LOG_INFO("IR遥控: 设置温度 19°C");
}

void on5() {
    smartTempController.setTargetTemperature(20);  // 20°C
    buzzer.playSound(BUZZER_SOUND_CONFIRM); // 确认提示音
    LOG_INFO("IR遥控: 设置温度 20°C");
}

void on6() {
    smartTempController.setTargetTemperature(21);  // 21°C
    buzzer.playSound(BUZZER_SOUND_CONFIRM); // 确认提示音
    LOG_INFO("IR遥控: 设置温度 21°C");
}

void on7() {
    smartTempController.setTargetTemperature(22);  // 22°C
    buzzer.playSound(BUZZER_SOUND_CONFIRM); // 确认提示音
    LOG_INFO("IR遥控: 设置温度 22°C");
}

void on8() {
    smartTempController.setTargetTemperature(23);  // 23°C
    buzzer.playSound(BUZZER_SOUND_CONFIRM); // 确认提示音
    LOG_INFO("IR遥控: 设置温度 23°C");
}

void on9() {
    smartTempController.setTargetTemperature(30);  // 30°C (最高)
    buzzer.playSound(BUZZER_SOUND_CONFIRM); // 确认提示音
    LOG_INFO("IR遥控: 设置温度 30°C");
}

// 功能键回调函数 - 模仿按键逻辑
void onUp() {
    // 上方向键 = 增加温度
    smartTempController.adjustTargetTemperature(+1);
    buzzer.playSound(BUZZER_SOUND_CONFIRM); // 确认提示音
    LOG_INFO("IR遥控: 温度增加 1°C");
}

void onDown() {
    // 下方向键 = 减少温度
    smartTempController.adjustTargetTemperature(-1);
    buzzer.playSound(BUZZER_SOUND_CONFIRM); // 确认提示音
    LOG_INFO("IR遥控: 温度减少 1°C");
}

void onLeft() {
    // 左方向键 = 模式切换 (循环切换)
    SmartTemperatureMode currentMode = smartTempController.getCurrentMode();
    SmartTemperatureMode nextMode;
    
    switch(currentMode) {
        case SMART_MODE_ECO:
            nextMode = SMART_MODE_SLEEP;
            break;
        case SMART_MODE_SLEEP:
            nextMode = SMART_MODE_HEAT;
            break;
        case SMART_MODE_HEAT:
            nextMode = SMART_MODE_AUTO;
            break;
        case SMART_MODE_AUTO:
            nextMode = SMART_MODE_ECO;
            break;
        default:
            nextMode = SMART_MODE_AUTO;
            break;
    }
    
    smartTempController.setMode(nextMode);
    buzzer.playSound(BUZZER_SOUND_MODE_SWITCH); // 模式切换提示音
    LOG_INFO("IR遥控: 模式切换");
}

void onRight() {
    // 右方向键 = 模式切换 (循环切换)
    SmartTemperatureMode currentMode = smartTempController.getCurrentMode();
    SmartTemperatureMode nextMode;
    
    switch(currentMode) {
        case SMART_MODE_ECO:
            nextMode = SMART_MODE_AUTO;
            break;
        case SMART_MODE_AUTO:
            nextMode = SMART_MODE_HEAT;
            break;
        case SMART_MODE_HEAT:
            nextMode = SMART_MODE_SLEEP;
            break;
        case SMART_MODE_SLEEP:
            nextMode = SMART_MODE_ECO;
            break;
        default:
            nextMode = SMART_MODE_AUTO;
            break;
    }
    
    smartTempController.setMode(nextMode);
    buzzer.playSound(BUZZER_SOUND_MODE_SWITCH); // 模式切换提示音
    LOG_INFO("IR遥控: 模式切换");
}

void onOk() {
    // OK键 = 电源开关
    if (smartTempController.isPowerOn()) {
        smartTempController.powerOff();
        buzzer.playSound(BUZZER_SOUND_POWER_OFF); // 关机提示音
        LOG_INFO("IR遥控: 关闭电源");
    } else {
        smartTempController.powerOn();
        buzzer.playSound(BUZZER_SOUND_POWER_ON); // 开机提示音
        LOG_INFO("IR遥控: 开启电源");
    }
}

void onStar() {
    // *键 = 切换到ECO节能模式
    smartTempController.setMode(SMART_MODE_ECO);
    buzzer.playSound(BUZZER_SOUND_MODE_SWITCH); // 模式切换提示音
    LOG_INFO("IR遥控: 切换到ECO模式");
}

void onHash() {
    // #键 = 切换到AUTO自动模式
    smartTempController.setMode(SMART_MODE_AUTO);
    buzzer.playSound(BUZZER_SOUND_MODE_SWITCH); // 模式切换提示音
    LOG_INFO("IR遥控: 切换到AUTO模式");
}



#endif