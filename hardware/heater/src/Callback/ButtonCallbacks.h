#ifndef BUTTON_CALLBACKS_H
#define BUTTON_CALLBACKS_H

#include <../include/Log/LogUtil.h>
#include <../include/Hardware/Button.h>
#include <../include/Hardware/IPS240.h>
#include <../include/Hardware/HeatingVentilation.h>
#include <../include/Hardware/DHT11Sensor.h>
#include <../include/Hardware/SmartTemperatureController.h>

// 外部对象声明
extern IPS240 IPS;
extern HeatingVentilation hvac;
extern DHT11Sensor environmentDHT11; // 环境温湿度传感器
extern DHT11Sensor stoveDHT11;       // 炉子温湿度传感器
extern SmartTemperatureController smartTempController;

/* ================== 硬件按键回调函数 ================== */

// 按键0回调（引脚36）- 模式切换
void onButton0(ButtonEvent event) {
    static int currentMode = 1;
    String modeNames[] = {"ECO", "SLEEP", "HEAT", "AUTO"};
    switch(event) {
        case BUTTON_CLICK:
            currentMode = (currentMode % 4) + 1;
            
            // 设置智能温度控制器模式
            switch(currentMode) {
                case 1:
                    smartTempController.setMode(SMART_MODE_ECO);
                    break;
                case 2:
                    smartTempController.setMode(SMART_MODE_SLEEP);
                    break;
                case 3:
                    smartTempController.setMode(SMART_MODE_HEAT);
                    break;
                case 4:
                    smartTempController.setMode(SMART_MODE_AUTO);
                    break;
            }
            
            IPS.updateSTOVEMode(currentMode);
            IPS.updateText("模式: " + modeNames[currentMode - 1]);
            break;
        case BUTTON_LONG_PRESS:
            currentMode = 1;
            smartTempController.setMode(SMART_MODE_ECO);
            IPS.updateSTOVEMode(currentMode);
            IPS.updateText("ECO模式");
            break;
        case BUTTON_LONG_PRESS_4S:
            IPS.updateText("WiFi Reset");
            break;
        case BUTTON_LONG_PRESS_8S:
            IPS.updateText("Factory Reset");
            break;
    }
}

// 按键1回调（引脚37）- 温度增加
void onButton1(ButtonEvent event) {
    static int presetTemp = 22;
    static int lastActualTemp = 20;
    
    switch(event) {
        case BUTTON_CLICK:
            if (presetTemp < 30) {
                presetTemp++;
                
                int actualTemp;
                if (stoveDHT11.isValid()) {
                    actualTemp = stoveDHT11.getTemperature();
                    lastActualTemp = actualTemp;
                } else {
                    actualTemp = lastActualTemp;
                    if (actualTemp < presetTemp) actualTemp++;
                    lastActualTemp = actualTemp;
                }
                
                IPS.updateSTOVEtemperature(actualTemp, presetTemp);
                hvac.setPresetTemperature(presetTemp);
                hvac.updateActualTemperature(actualTemp);
                IPS.updateText("温度: " + String(presetTemp) + "C");
            }
            break;
        case BUTTON_LONG_PRESS:
            if (presetTemp < 25) {
                presetTemp += 5;
                if (presetTemp > 30) presetTemp = 30;
                
                int actualTemp;
                if (stoveDHT11.isValid()) {
                    actualTemp = stoveDHT11.getTemperature();
                    lastActualTemp = actualTemp;
                } else {
                    actualTemp = lastActualTemp;
                    if (actualTemp < presetTemp) actualTemp += 3;
                    lastActualTemp = actualTemp;
                }
                
                IPS.updateSTOVEtemperature(actualTemp, presetTemp);
                hvac.setPresetTemperature(presetTemp);
                hvac.updateActualTemperature(actualTemp);
                IPS.updateText("温度: " + String(presetTemp) + "C");
            }
            break;
        case BUTTON_LONG_PRESS_4S:
            hvac.setPresetTemperature(30);
            hvac.setFanSpeed(100);
            hvac.setPower(true);
            IPS.updateSTOVEtemperature(30, 30);
            IPS.updateText("最高温度: 30C");
            break;
        case BUTTON_LONG_PRESS_8S:
            hvac.setFanSpeed(100);
            hvac.setPower(true);
            hvac.setAutoControlEnabled(false);
            hvac.setHeater(true);
            IPS.updateText("最大功率模式");
            break;
    }
}

// 按键2回调（引脚38）- 温度减少
void onButton2(ButtonEvent event) {
    static int presetTemp = 22;
    static int lastActualTemp = 20;
    
    switch(event) {
        case BUTTON_CLICK:
            if (presetTemp > 16) {
                presetTemp--;
                
                int actualTemp;
                if (stoveDHT11.isValid()) {
                    actualTemp = stoveDHT11.getTemperature();
                    lastActualTemp = actualTemp;
                } else {
                    actualTemp = lastActualTemp;
                    if (actualTemp > presetTemp) actualTemp--;
                    lastActualTemp = actualTemp;
                }
                
                IPS.updateSTOVEtemperature(actualTemp, presetTemp);
                hvac.setPresetTemperature(presetTemp);
                hvac.updateActualTemperature(actualTemp);
                IPS.updateText("温度: " + String(presetTemp) + "C");
            }
            break;
        case BUTTON_LONG_PRESS:
            if (presetTemp > 20) {
                presetTemp -= 5;
                if (presetTemp < 16) presetTemp = 16;
                
                int actualTemp;
                if (stoveDHT11.isValid()) {
                    actualTemp = stoveDHT11.getTemperature();
                    lastActualTemp = actualTemp;
                } else {
                    actualTemp = lastActualTemp;
                    if (actualTemp > presetTemp) actualTemp -= 3;
                    lastActualTemp = actualTemp;
                }
                
                IPS.updateSTOVEtemperature(actualTemp, presetTemp);
                hvac.setPresetTemperature(presetTemp);
                hvac.updateActualTemperature(actualTemp);
                IPS.updateText("温度: " + String(presetTemp) + "C");
            }
            break;
        case BUTTON_LONG_PRESS_4S:
            hvac.setPresetTemperature(16);
            hvac.setFanSpeed(30);
            hvac.setPower(true);
            IPS.updateSTOVEtemperature(16, 16);
            IPS.updateText("最低温度: 16C");
            break;
        case BUTTON_LONG_PRESS_8S:
            hvac.setFanSpeed(30);
            hvac.setPower(true);
            hvac.setAutoControlEnabled(false);
            hvac.setHeater(false);
            IPS.updateText("节能模式");
            break;
    }
}

// 按键3回调（引脚39）- 电源开关和风扇控制
void onButton3(ButtonEvent event) {
    static bool isPowerOn = false;
    static int currentFanSpeed = 50;
    switch(event) {
        case BUTTON_CLICK:
            isPowerOn = !isPowerOn;
            hvac.setPower(isPowerOn);
            IPS.updateSTOVEStatus(isPowerOn);
            IPS.updateText(isPowerOn ? "电源: 开启" : "电源: 关闭");
            break;
        case BUTTON_LONG_PRESS:
            currentFanSpeed += 20;
            if (currentFanSpeed > 100) currentFanSpeed = 20;
            hvac.setFanSpeed(currentFanSpeed);
            hvac.setPower(true);
            IPS.updateText("风扇速度: " + String(currentFanSpeed) + "%");
            break;
        case BUTTON_LONG_PRESS_4S:
            hvac.setFanSpeed(100);
            hvac.setPower(true);
            hvac.setHeater(true);
            IPS.updateText("风扇最大功率");
            break;
        case BUTTON_LONG_PRESS_8S:
            hvac.setPower(false);
            isPowerOn = false;
            IPS.updateSTOVEStatus(false);
            IPS.updateText("设备已关闭");
            break;
    }
}

#endif