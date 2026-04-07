#ifndef SMART_TEMPERATURE_BUTTON_CALLBACKS_H
#define SMART_TEMPERATURE_BUTTON_CALLBACKS_H

#include <../include/Log/LogUtil.h>
#include <../include/Hardware/Button.h>
#include <../include/Hardware/SmartTemperatureController.h>
#include <../include/Hardware/Buzzer.h>
#include <../include/Hardware/IPS240.h>
#include <../include/Network/WiFiProvision.h>
#include <../include/Network/APControl.h>

// 外部对象声明
extern SmartTemperatureController smartTempController;
extern Buzzer buzzer;
extern IPS240 IPS;

/* ================== 智能温度控制按键回调函数 ================== */

// 电源按钮回调（引脚36）
void onPowerButton(ButtonEvent event) {
    switch(event) {
        case BUTTON_CLICK:
            // 单击：电源开关切换
            if (smartTempController.isPowerOn()) {
                smartTempController.powerOff();
                buzzer.playSound(BUZZER_SOUND_POWER_OFF);  // 关机提示音
                LOG_INFO_MODULE("SMART_TEMP", "用户通过按键关闭电源");
            } else {
                smartTempController.powerOn();
                buzzer.playSound(BUZZER_SOUND_POWER_ON);   // 开机提示音
                LOG_INFO_MODULE("SMART_TEMP", "用户通过按键开启电源");
            }
            break;
            
        case BUTTON_LONG_PRESS:
            // 长按2秒：进入ECO节能模式
            if (smartTempController.isPowerOn()) {
                smartTempController.setMode(SMART_MODE_ECO);
                LOG_INFO_MODULE("SMART_TEMP", "用户长按切换到ECO节能模式");
            }
            break;
            
        case BUTTON_LONG_PRESS_4S:
            // 长按4秒：进入AP控制模式
            LOG_INFO_MODULE("SMART_TEMP", "用户长按4秒进入AP控制模式");
            apControl.startAP();
            buzzer.playSound(BUZZER_SOUND_CONFIRM); // 确认提示音
            LOG_INFO_MODULE("SMART_TEMP", "AP控制模式已启动，请连接热点进行配置");
            break;
            
        case BUTTON_LONG_PRESS_8S:
            // 长按8秒：启动配网模式
            LOG_INFO_MODULE("SMART_TEMP", "用户长按8秒启动配网模式");
            WiFiProvision::getInstance()->startProvisionMode();
            buzzer.playSound(BUZZER_SOUND_ALARM); // 配网模式提示音
            LOG_INFO_MODULE("SMART_TEMP", "配网模式已启动，请连接热点配置WiFi");
            break;
    }
}

// 模式切换按钮回调（引脚37）
void onModeButton(ButtonEvent event) {
    switch(event) {
        case BUTTON_CLICK:
            // 单击切换到下一个模式
            {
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
                LOG_INFO_MODULE("SMART_TEMP", "用户切换模式为: %d", nextMode);
            }
            break;
            
        case BUTTON_LONG_PRESS:
            // 长按直接切换到自动模式
            smartTempController.setMode(SMART_MODE_AUTO);
            buzzer.playSound(BUZZER_SOUND_MODE_SWITCH); // 模式切换提示音
            LOG_INFO_MODULE("SMART_TEMP", "用户长按切换到AUTO自动模式");
            break;
    }
}

// 增加温度/档位按钮回调（引脚38）
void onIncreaseButton(ButtonEvent event) {
    switch(event) {
        case BUTTON_CLICK:
            // 单击增加1度
            smartTempController.adjustTargetTemperature(+1);
            buzzer.playSound(BUZZER_SOUND_CONFIRM); // 确认提示音
            LOG_INFO_MODULE("SMART_TEMP", "用户增加温度1度");
            break;
            
        case BUTTON_LONG_PRESS:
            // 长按增加5度
            smartTempController.adjustTargetTemperature(+5);
            buzzer.playSound(BUZZER_SOUND_CONFIRM); // 确认提示音
            LOG_INFO_MODULE("SMART_TEMP", "用户长按增加温度5度");
            break;
            
        case BUTTON_LONG_PRESS_4S:
            // 4秒长按设置为最高温度
            smartTempController.setTargetTemperature(30);
            buzzer.playSound(BUZZER_SOUND_CONFIRM); // 确认提示音
            LOG_INFO_MODULE("SMART_TEMP", "用户长按4秒设置最高温度30°C");
            break;
            
        case BUTTON_LONG_PRESS_8S:
            // 8秒长按手动开启加热
            smartTempController.manualHeatingOn();
            buzzer.playSound(BUZZER_SOUND_CONFIRM); // 确认提示音
            LOG_INFO_MODULE("SMART_TEMP", "用户长按8秒手动开启加热");
            break;
    }
}

// 减少温度/档位按钮回调（引脚39）
void onDecreaseButton(ButtonEvent event) {
    switch(event) {
        case BUTTON_CLICK:
            // 单击减少1度
            smartTempController.adjustTargetTemperature(-1);
            buzzer.playSound(BUZZER_SOUND_CONFIRM); // 确认提示音
            LOG_INFO_MODULE("SMART_TEMP", "用户减少温度1度");
            break;
            
        case BUTTON_LONG_PRESS:
            // 长按减少5度
            smartTempController.adjustTargetTemperature(-5);
            buzzer.playSound(BUZZER_SOUND_CONFIRM); // 确认提示音
            LOG_INFO_MODULE("SMART_TEMP", "用户长按减少温度5度");
            break;
            
        case BUTTON_LONG_PRESS_4S:
            // 4秒长按设置为最低温度
            smartTempController.setTargetTemperature(16);
            buzzer.playSound(BUZZER_SOUND_CONFIRM); // 确认提示音
            LOG_INFO_MODULE("SMART_TEMP", "用户长按4秒设置最低温度16°C");
            break;
            
        case BUTTON_LONG_PRESS_8S:
            // 8秒长按手动开启风机
            smartTempController.manualFanOn();
            buzzer.playSound(BUZZER_SOUND_CONFIRM); // 确认提示音
            LOG_INFO_MODULE("SMART_TEMP", "用户长按8秒手动开启风机");
            break;
    }
}

/* ================== 智能温度控制器事件回调函数 ================== */

// 外部对象声明
extern DHT11Sensor environmentDHT11;
extern DHT11Sensor stoveDHT11;
extern SmartTemperatureController smartTempController;

// 智能温度控制器事件回调函数
void onSmartTemperatureEvent(SmartTemperatureEvent event, int currentTemp, int targetTemp, bool isHeating, bool isFanOn) {
    switch(event) {
        case SMART_EVENT_OVERHEAT_WARNING:
            // 过热警告 - 显示警告界面并播放警报
            IPS.showWarning("温度过高警告！请立即检查设备");
            buzzer.playSound(BUZZER_SOUND_TEMPERATURE_HIGH, 10); // 连续播放高温警告
            LOG_ERROR("温度控制器发出过热警告，当前温度: %d°C，目标温度: %d°C", currentTemp, targetTemp);
            break;
            
        case SMART_EVENT_SENSOR_ERROR:
            // 传感器错误
            IPS.showWarning("温度传感器错误！请检查设备连接");
            buzzer.playSound(BUZZER_SOUND_WARNING, 3); // 播放警告音
            LOG_ERROR("温度传感器发生错误，当前温度: %d°C", currentTemp);
            break;
            
        case SMART_EVENT_MODE_CHANGED:
            // 模式改变
            LOG_INFO("温度控制器模式改变，当前温度: %d°C，目标温度: %d°C", currentTemp, targetTemp);
            break;
            
        case SMART_EVENT_POWER_ON:
            // 电源开启 - 局部刷新相关状态
            IPS.updateSTOVEStatus(true); // 更新电源状态
            IPS.updateSTOVEMode(smartTempController.getCurrentMode()); // 更新模式显示
            
            // 立即更新最新数据
            if (environmentDHT11.isValid()) {
                IPS.updateTemperature((int)environmentDHT11.getTemperature());
                IPS.updateHumidity((int)environmentDHT11.getHumidity());
            }
            
            if (stoveDHT11.isValid()) {
                IPS.updateSTOVEtemperature(currentTemp, targetTemp);
            }
            
            LOG_INFO("温度控制器电源开启，局部界面已更新");
            break;
            
        case SMART_EVENT_POWER_OFF:
            // 电源关闭 - 局部刷新电源状态
            IPS.updateSTOVEStatus(false); // 更新电源状态
            LOG_INFO("温度控制器电源关闭，当前温度: %d°C", currentTemp);
            break;
            
        case SMART_EVENT_TARGET_REACHED:
            // 达到目标温度 - 局部刷新温度显示
            if (stoveDHT11.isValid()) {
                IPS.updateSTOVEtemperature(currentTemp, targetTemp);
            }
            
            LOG_INFO("温度控制器达到目标温度，温度显示已更新");
            break;
            
        default:
            // 其他事件暂时不处理
            LOG_INFO("收到温度控制器事件: %d，当前温度: %d°C，目标温度: %d°C", event, currentTemp, targetTemp);
            break;
    }
}

#endif // SMART_TEMPERATURE_BUTTON_CALLBACKS_H