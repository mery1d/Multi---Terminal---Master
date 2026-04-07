#include <Arduino.h>
#include "Hardware/Key.h"
#include "Log/LogUtil.h"
#include "Hardware/Light.h"
#include "Network/BlinkerHandler.h"
#include "Network/WiFiProvision.h"

// 全局指针
LightController *Light_Key = nullptr;
IPS240Display *IPS_Key = nullptr;

// 按键引脚定义
const int Keys[] = {D3};
const int button_cnt = sizeof(Keys) / sizeof(Keys[0]);

/**
 * 按键状态结构体（完善所有状态标记）
 */
struct ButtonState {
    unsigned long lastPressTime = 0; // 最近一次按下时间
    unsigned long lastReleaseTime = 0; // 最近一次释放时间
    int pressCount = 0; // 按键次数
    bool lastState = HIGH; // 上一次状态
    bool isLongPressHandled = false; // 基础长按是否已处理
    bool isLongPress4sNotified = false; // 4秒提示是否已输出
    bool isLongPress4sHandled = false; // 4秒操作是否已处理
    bool isLongPress8sHandled = false; // 8秒操作是否已处理
    bool waitingSecondPress = false; // 是否等待第二次点击
    void (*callback)(ButtonEvent) = nullptr; // 回调
};

ButtonState buttonStates[button_cnt];

void static handleButtonEvent(ButtonEvent event);

/**
 * 按键初始化函数
 */
void Keys_Init(LightController *Light, IPS240Display *IPS) {
    Serial.begin(115200);
    Light_Key = Light;
    IPS_Key = IPS;
    for (int i = 0; i < button_cnt; i++) {
        pinMode(Keys[i], INPUT_PULLUP);
    }
    LOG_INFO("按键模块初始化完成");
    setButtonCallback(0, handleButtonEvent);
}

void setButtonCallback(unsigned char index, void (*callback)(ButtonEvent)) {
    if (index < button_cnt) {
        buttonStates[index].callback = callback;
    }
}

/**
 * 按键扫描函数（恢复双击长按检测）
 */
void Keys_Scan() {
    unsigned long currentTime = millis();

    for (int i = 0; i < button_cnt; i++) {
        int currentState = digitalRead(Keys[i]);
        ButtonState &state = buttonStates[i];

        // 消抖处理
        if (currentState != state.lastState &&
            currentTime - state.lastPressTime < DEBOUNCE_TIME) {
            continue;
        }

        // 状态变化处理
        if (state.lastState != currentState) {
            state.lastState = currentState;

            if (currentState == LOW) {
                // 按键按下
                state.lastPressTime = currentTime;
                // 重置所有长按标记
                state.isLongPressHandled = false;
                state.isLongPress4sNotified = false;
                state.isLongPress4sHandled = false;
                state.isLongPress8sHandled = false;

                if (!state.waitingSecondPress ||
                    currentTime - state.lastReleaseTime > CLICK_INTERVAL) {
                    state.pressCount = 1;
                    LOG_DEBUG("按键%d: 第一次按下", i);
                } else if (state.waitingSecondPress) {
                    state.pressCount = 2; // 第二次按下，为双击长按做准备
                    LOG_DEBUG("按键%d: 第二次按下（可能双击长按）", i);
                    state.waitingSecondPress = false;
                }
            } else {
                // 按键释放
                // 处理长按4秒后释放的情况
                if (state.pressCount == 1 &&
                    currentTime - state.lastPressTime >= LONG_PRESS_4S_TIME &&
                    currentTime - state.lastPressTime < LONG_PRESS_8S_TIME &&
                    !state.isLongPress4sHandled) {
                    if (state.callback) state.callback(BUTTON_LONG_PRESS_4S);
                    LOG_INFO("按键%d: 4-8秒内释放，触发配网", i);
                    state.isLongPress4sHandled = true;
                }

                if (state.callback) {
                    state.callback(BUTTON_RELEASE);
                }

                unsigned long pressDuration = currentTime - state.lastPressTime;
                state.lastReleaseTime = currentTime;

                if (state.pressCount == 1) {
                    if (pressDuration < LONG_PRESS_TIME) {
                        state.waitingSecondPress = true;
                    } else {
                        state.pressCount = 0;
                        state.waitingSecondPress = false;
                    }
                } else if (state.pressCount == 2) {
                    if (pressDuration < LONG_PRESS_TIME) {
                        if (state.callback) state.callback(BUTTON_DOUBLE_CLICK);
                        LOG_INFO("按键%d: 双击", i);
                    }
                    state.pressCount = 0;
                }
            }
        }

        // 长按检测（按时间从短到长）
        if (currentState == LOW) {
            // 按键保持按下状态
            unsigned long pressDuration = currentTime - state.lastPressTime;

            // 1. 双击长按检测（优先级最高，先处理）
            if (state.pressCount == 2 &&
                pressDuration >= LONG_PRESS_TIME &&
                !state.isLongPressHandled) {
                state.isLongPressHandled = true;
                if (state.callback) state.callback(BUTTON_DOUBLE_LONG);
                LOG_INFO("按键%d: 双击后长按（亮度调节）", i);
                state.pressCount = 0; // 消费此次按键
                state.waitingSecondPress = false;
                continue; // 优先处理亮度调节，跳过其他长按检测
            }

            // 2. 基础长按（0.8秒）
            if (state.pressCount == 1 &&
                pressDuration >= LONG_PRESS_TIME &&
                !state.isLongPressHandled) {
                state.isLongPressHandled = true;
                if (state.callback) state.callback(BUTTON_LONG_PRESS);
                LOG_INFO("按键%d: 基础长按（%dms）", i, LONG_PRESS_TIME);
            }

            // 3. 长按4秒提示（仅提示，不执行操作）
            if (state.pressCount == 1 &&
                pressDuration >= LONG_PRESS_4S_TIME &&
                pressDuration < LONG_PRESS_8S_TIME &&
                !state.isLongPress4sNotified) {
                state.isLongPress4sNotified = true;
                LOG_INFO("按键%d: 长按4秒提示 - 松开启动配网，长按至8秒恢复出厂", i);
                // 可添加LED闪烁提示
                // if (Light_Key) Light_Key->blink(500);  // 500ms闪烁一次
            }

            // 4. 长按8秒（恢复出厂）
            if (state.pressCount == 1 &&
                pressDuration >= LONG_PRESS_8S_TIME &&
                !state.isLongPress8sHandled) {
                state.isLongPress8sHandled = true;
                if (state.callback) state.callback(BUTTON_LONG_PRESS_8S);
                LOG_INFO("按键%d: 长按8秒，触发恢复出厂", i);
                state.pressCount = 0; // 消费此次按键
                state.waitingSecondPress = false;
            }
        }

        // 单击超时检测
        if (state.waitingSecondPress &&
            currentTime - state.lastReleaseTime > CLICK_INTERVAL) {
            if (state.pressCount == 1) {
                if (state.callback) state.callback(BUTTON_CLICK);
                LOG_INFO("按键%d: 单击", i);
            }
            state.pressCount = 0;
            state.waitingSecondPress = false;
        }
    }
}

/**
 * 按键事件回调（完整恢复所有功能）
 */
void static handleButtonEvent(ButtonEvent event) {
    static unsigned long lastAdjustTime = 0;
    static bool isAdjusting = false;
    static bool increase = false;
    static int currentBrightness = Light_Key ? Light_Key->getCurrentBrightnessPercent() : 50;

    LightColorMode currentMode = Light_Key ? Light_Key->getCurrentMode() : (LightColorMode) 0;
    switch (event) {
        case BUTTON_CLICK:
            if (Light_Key && !Light_Key->isLightOn()) {
                Light_Key->turnOn();
                if (IPS_Key) {
                    IPS_Key->updateLightStatus(true);
                    IPS_Key->updateLightBrightness(Light_Key->getCurrentBrightnessPercent());
                    IPS_Key->updateLightMode(Light_Key->getCurrentMode());
                }
                Btn_t("on");
                LOG_INFO("操作: 单击 - LED开启");
            } else if (Light_Key) {
                Light_Key->turnOff();
                if (IPS_Key) {
                    IPS_Key->updateLightStatus(false);
                    IPS_Key->updateLightBrightness(0);
                    IPS_Key->updateLightMode(4);
                }
                Btn_t("off");
                LOG_INFO("操作: 单击 - LED关闭");
            }
            break;

        case BUTTON_DOUBLE_CLICK:
            if (Light_Key && Light_Key->isLightOn()) {
                currentMode = (LightColorMode) ((currentMode + 1) % 4);
                Light_Key->setColorMode(currentMode);
                if (IPS_Key) IPS_Key->updateLightMode(currentMode);
                LOG_INFO("操作: 双击 - 模式切换");
            } else {
                LOG_INFO("操作: 双击 - LED已关闭，无法切换模式");
            }
            break;

        case BUTTON_LONG_PRESS:
            LOG_INFO("操作: 基础长按（0.8秒）- 未分配功能");
            break;

        case BUTTON_LONG_PRESS_4S:
            LOG_INFO("操作: 4-8秒内释放 - 启动配网模式");
            // if (Light_Key) Light_Key->stopBlink();  // 停止闪烁
            IPS_Key->updateText("WiFi Config...");
            WiFiProvision::getInstance()->startProvisionMode();
            IPS_Key->initDisplay();
            break;

        case BUTTON_LONG_PRESS_8S:
            LOG_INFO("操作: 长按8秒 - 执行恢复出厂设置");
            // if (Light_Key) Light_Key->stopBlink();  // 停止闪烁
            WiFiProvision::getInstance()->factoryReset();
            break;

        case BUTTON_DOUBLE_LONG: // 双击后长按（恢复亮度调节）
            LOG_INFO("当前亮度: %d%%，开始调节", currentBrightness);
            if (Light_Key && Light_Key->isOn) {
                if (!isAdjusting) {
                    // 首次进入长按状态时切换方向
                    increase = !increase;
                    isAdjusting = true;
                    lastAdjustTime = millis();
                    LOG_INFO("亮度%s中...", increase ? "增加" : "减少");
                }

                // 持续调节（每50ms一步）
                while (digitalRead(D3) == LOW) {
                    // 保持检测按键状态
                    if (millis() - lastAdjustTime >= 50) {
                        lastAdjustTime = millis();

                        // 按当前方向调节
                        currentBrightness = increase
                                                ? min(currentBrightness + 1, 100)
                                                : // 增加
                                                max(currentBrightness - 1, 0); // 减少

                        // 更新硬件和UI
                        if (Light_Key) Light_Key->setBrightnessPercent(currentBrightness);
                        if (IPS_Key) IPS_Key->updateLightBrightness(currentBrightness);

                        // 同步到APP
                        Slider2(currentBrightness);
                    }
                    yield(); // 让ESP8266处理后台任务
                }

                // 退出长按状态
                isAdjusting = false;
                LOG_INFO("亮度设置完成: %d%%", currentBrightness);
            } else {
                LOG_INFO("操作: 双击后长按 - LED已关闭，无法调节亮度");
            }
            break;

        case BUTTON_RELEASE:
            // 释放时停止所有闪烁
            // if (Light_Key) Light_Key->stopBlink();
            isAdjusting = false; // 确保亮度调节正确结束
            break;
    }
}
