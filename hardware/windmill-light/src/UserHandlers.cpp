// 模块日志配置
#define LOG_MODULE_NAME "USER_HANDLERS"

#include "UserHandlers.h"
#include "Log/LogUtil.h"
#include "Hardware/Communication/BLEControl.h"
#include "Hardware/Communication/APControl.h"
#include "Hardware/Core/WindmillLight.h"
#include "Hardware/Input/ButtonManager.h"

// 外部声明全局对象
extern BLEControl bleControl;
extern APControl apControl;
extern WindmillLight windmillLight;

// #define LOG_MODULE_DISABLE 1

// ------------------- 按键回调函数实现 -------------------
void handleButtonEvent1(ButtonEvent event) {
    // 每次操作都获取当前实际值，确保与旋转编码器同步
    static int windmillSpeed = windmillLight.getWindmillSpeed();
    
    // 检查是否超时，如果超时则任何按键操作都重置运行时间并唤醒设备
    if (windmillLight.isTimedOut()) {
        LOG_INFO("设备超时，按键操作唤醒并重置运行时间");
        windmillLight.resetRunTime();
        windmillLight.turnAllOn();
        // 重置静态变量
        windmillSpeed = windmillLight.getWindmillSpeed();
        return;
    }
    
    LOG_INFO("按键风车事件: %d", event);
    switch (event) {
        case BUTTON_CLICK:
            LOG_INFO("按键风车: 单击 - 单独开关风车");
            if (windmillLight.isWindmillOn()) {
                windmillLight.turnWindmillOff();
            } else {
                windmillLight.turnWindmillOn();
            }
            break;
        case BUTTON_DOUBLE_CLICK:
            LOG_INFO("按键风车: 双击 - 一起开关风车和灯");
            if (windmillLight.isWindmillOn() || windmillLight.isLightOn()) {
                windmillLight.turnAllOff();
            } else {
                windmillLight.turnAllOn();
            }
            break;
        case BUTTON_TRIPLE_CLICK:
            LOG_INFO("按键风车: 三击 - 切换风车旋转方向");
            windmillLight.toggleWindmillDirection();
            // 立即更新AP控制状态，确保界面同步
            apControl.updateState();
            apControl.sendStateToAllClients();
            bleControl.sendStatusUpdate();
            break;
        case BUTTON_LONG_PRESS:
            if (!windmillLight.isWindmillOn()) {
                LOG_INFO("风车当前关不做操作");
                return;
            }
            // 更新静态变量为当前实际值，确保与蓝牙调整同步
            windmillSpeed = windmillLight.getWindmillSpeed();
            LOG_INFO("按键风车: 基础长按 - 调节风车转速");
            // 根据增减方向调节转速
            if (buttonManager.getButton(0).getIncrease()) {
                if (windmillSpeed < 100) {
                    windmillSpeed += 1;
                }
            } else {
                if (windmillSpeed > 0) {
                    windmillSpeed -= 1;
                }
            }
            windmillLight.setWindmillSpeed(windmillSpeed);
            break;
        case BUTTON_RELEASE:
            LOG_INFO("按键风车: 按键释放");
            break;
        case BUTTON_LONG_PRESS_4S:
            LOG_INFO("按键风车: 4-8秒内释放 - 不做操作");
            break;
        case BUTTON_LONG_PRESS_8S:
            LOG_INFO("按键风车: 长按8秒 - 不做操作");
            break;
        default:
            break;
    }
    
    // 更新状态到Web界面
    apControl.updateState();
    // 更新状态到蓝牙
    bleControl.sendStatusUpdate();
}

void handleButtonEvent2(ButtonEvent event) {
    // 每次操作都获取当前实际值，确保与旋转编码器同步
    static int lightBrightness = windmillLight.getLightBrightness();
    
    // 检查是否超时，如果超时则任何按键操作都重置运行时间并唤醒设备
    if (windmillLight.isTimedOut()) {
        LOG_INFO("设备超时，按键操作唤醒并重置运行时间");
        windmillLight.resetRunTime();
        windmillLight.turnAllOn();
        // 重置静态变量
        lightBrightness = windmillLight.getLightBrightness();
        return;
    }
    
    LOG_INFO("按键灯事件: %d", event);
    switch (event) {
        case BUTTON_CLICK:
            LOG_INFO("按键灯: 单击 - 单独开关灯");
            if (windmillLight.isLightOn()) {
                windmillLight.turnLightOff();
            } else {
                windmillLight.turnLightOn();
            }
            break;
        case BUTTON_DOUBLE_CLICK:
            LOG_INFO("按键灯: 双击 - 一起开关风车和灯");
            if (windmillLight.isWindmillOn() || windmillLight.isLightOn()) {
                windmillLight.turnAllOff();
            } else {
                windmillLight.turnAllOn();
            }
            break;
        case BUTTON_TRIPLE_CLICK:
            LOG_INFO("按键灯: 三击 - 切换风车旋转方向");
            windmillLight.toggleWindmillDirection();
            // 立即更新AP控制状态，确保界面同步
            apControl.updateState();
            apControl.sendStateToAllClients();
            bleControl.sendStatusUpdate();
            break;
        case BUTTON_LONG_PRESS:
            LOG_INFO("按键灯: 基础长按 - 调节灯亮度");
            if (!windmillLight.isLightOn()) {
                LOG_INFO("当前灯关不做操作");
                return;
            }
            // 更新静态变量为当前实际值，确保与蓝牙调整同步
            lightBrightness = windmillLight.getLightBrightness();
            // 根据增减方向调节亮度
            if (buttonManager.getButton(1).getIncrease()) {
                 // 增加亮度
                if (lightBrightness < 100) {
                    lightBrightness += 1;
                }
            } else {
                 // 减少亮度
                if (lightBrightness > 0) {
                    lightBrightness -= 1;
                }
            }
            windmillLight.setLightBrightness(lightBrightness);
            break;
        case BUTTON_RELEASE:
            LOG_INFO("按键灯: 按键释放");
            break;
        case BUTTON_LONG_PRESS_4S:
            LOG_INFO("按键灯: 4-8秒内释放 - 不做操作");
            break;
        case BUTTON_LONG_PRESS_8S:
            LOG_INFO("按键灯: 长按8秒 - 不做操作");
            break;
        default:
            break;
    }
    
    // 更新状态到Web界面
    apControl.updateState();
    // 更新状态到蓝牙
    bleControl.sendStatusUpdate();
}
