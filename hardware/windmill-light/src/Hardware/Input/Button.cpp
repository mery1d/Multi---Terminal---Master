// 按键模块日志配置
#define LOG_MODULE_NAME "BUTTON"
#define LOG_MODULE_DISABLE 0  // 禁用Button模块所有日志

#include <Arduino.h>
#include "Hardware/Input/Button.h"
#include "Log/LogUtil.h"


/**
 * 构造函数
 */
Button::Button(int pin, const char* name) : 
    pin_(pin),
    name_(name),
    callback_(nullptr),
    eventSuppressed_(false),
    lastPressTime_(0),
    lastReleaseTime_(0),
    stateChangeTime_(0),
    lastAdjustTime_(0),
    pressCount_(0),
    lastState_(HIGH),
    currentState_(HIGH),
    isLongPressHandled_(false),
    isLongPress4sNotified_(false),
    isLongPress4sHandled_(false),
    isLongPress8sHandled_(false),
    waitingSecondPress_(false),
    isAdjusting_(false),
    increase_(false) {
}

/**
 * 初始化按键
 */
void Button::init() {
    pinMode(pin_, INPUT_PULLUP);
    LOG_INFO("按键%s初始化完成，引脚: %d", getName(), pin_);
}

/**
 * 设置按键事件回调函数
 */
void Button::setCallback(ButtonCallback callback) {
    callback_ = callback;
}

/**
 * 获取当前按键引脚
 */
int Button::getPin() const {
    return pin_;
}

/**
 * 获取当前按键名字
 */
const char* Button::getName() const {
    // 如果没有设置名字，返回引脚的字符串表示
    static char pinName[20];
    if (name_) {
        return name_;
    } else {
        // ESP32-C3按键名称映射
        if (pin_ == 8) {
            strcpy(pinName, "按键风车");
        } else if (pin_ == 6) {
            strcpy(pinName, "按键灯");
        } else {
            // 如果不是标准引脚，直接使用数字
            snprintf(pinName, sizeof(pinName), "按键%d", pin_);
        }
        return pinName;
    }
}

/**
 * 获取当前增减方向
 */
bool Button::getIncrease() const {
    return increase_;
}

/**
 * 获取当前按键状态
 */
int Button::getCurrentState() const {
    return currentState_;
}

/**
 * 设置事件屏蔽状态
 */
void Button::setEventSuppressed(bool suppressed) {
    eventSuppressed_ = suppressed;
}

/**
 * 获取事件屏蔽状态
 */
bool Button::isEventSuppressed() const {
    return eventSuppressed_;
}

/**
 * 触发按键事件
 */
void Button::triggerEvent(ButtonEvent event) {
    if (!eventSuppressed_ && callback_) {
        callback_(event);
    }
}

/**
 * 扫描按键状态
 */
void Button::scan() {
    unsigned long currentTime = millis();
    currentState_ = digitalRead(pin_);

    // 消抖处理
    if (currentState_ != lastState_) {
        if (currentTime - stateChangeTime_ < BUTTON_DEBOUNCE_TIME) {
            // 消抖时间内忽略状态变化
            return;
        }
        // 记录状态变化时间
        stateChangeTime_ = currentTime;
    }

    // 状态变化处理
    if (lastState_ != currentState_) {
        lastState_ = currentState_;

        if (currentState_ == LOW) {
            // 按键按下
            lastPressTime_ = currentTime;
            // 重置所有长按标记
            isLongPressHandled_ = false;
            isLongPress4sNotified_ = false;
            isLongPress4sHandled_ = false;
            isLongPress8sHandled_ = false;

            if (!waitingSecondPress_ ||
                currentTime - lastReleaseTime_ > BUTTON_CLICK_INTERVAL) {
                // 第一次按下，或者距离上次释放时间超过双击间隔
                pressCount_ = 1;
                LOG_INFO("按键%s: 第一次按下", getName());
            } else if (waitingSecondPress_) {
                // 检查是否是第三次按下
                if (pressCount_ == 2 && 
                    currentTime - lastReleaseTime_ <= BUTTON_CLICK_INTERVAL) {
                    // 第三次按下
                    pressCount_ = 3;
                    LOG_INFO("按键%s: 第三次按下", getName());
                    waitingSecondPress_ = false;
                } else {
                    // 第二次按下
                    pressCount_ = 2;
                    LOG_INFO("按键%s: 第二次按下", getName());
                    waitingSecondPress_ = false;
                }
            }
        } else {
            // 按键释放
            // 处理长按4秒后释放的情况
            if (pressCount_ == 1 &&
                currentTime - lastPressTime_ >= BUTTON_LONG_PRESS_4S_TIME &&
                currentTime - lastPressTime_ < BUTTON_LONG_PRESS_8S_TIME &&
                !isLongPress4sHandled_) {
                triggerEvent(BUTTON_LONG_PRESS_4S);
                LOG_INFO("按键%s: 4-8秒内释放，触发长按4秒", getName());
                isLongPress4sHandled_ = true;
            }

            triggerEvent(BUTTON_RELEASE);

            unsigned long pressDuration = currentTime - lastPressTime_;
            lastReleaseTime_ = currentTime;

            if (pressCount_ == 1) {
                if (pressDuration < BUTTON_LONG_PRESS_TIME) {
                    // 短暂按下，等待是否有第二次点击
                    waitingSecondPress_ = true;
                } else {
                    // 长按，不触发双击
                    pressCount_ = 0;
                    waitingSecondPress_ = false;
                }
            } else if (pressCount_ == 2) {
                if (pressDuration < BUTTON_LONG_PRESS_TIME) {
                    // 第二次按下时间较短，等待是否有第三次点击
                    waitingSecondPress_ = true;
                } else {
                    // 长按，触发双击
                    triggerEvent(BUTTON_DOUBLE_CLICK);
                    LOG_INFO("按键%s: 双击", getName());
                    pressCount_ = 0;
                    waitingSecondPress_ = false;
                }
            } else if (pressCount_ == 3) {
                if (pressDuration < BUTTON_LONG_PRESS_TIME) {
                    // 第三次按下时间较短，触发三击
                    triggerEvent(BUTTON_TRIPLE_CLICK);
                    LOG_INFO("按键%s: 三击", getName());
                }
                pressCount_ = 0;
                waitingSecondPress_ = false;
            }
        }
    }

    // 长按检测（按时间从短到长）
    if (currentState_ == LOW) {
        // 按键保持按下状态
        unsigned long pressDuration = currentTime - lastPressTime_;

        // 1. 双击长按检测（优先级最高，先处理）
        if (pressCount_ == 2 &&
            pressDuration >= BUTTON_LONG_PRESS_TIME &&
            !isLongPressHandled_) {
            isLongPressHandled_ = true;
            triggerEvent(BUTTON_DOUBLE_LONG);
            LOG_INFO("按键%s: 双击后长按", getName());
            pressCount_ = 0; // 消费此次按键
            waitingSecondPress_ = false;
            return; // 优先处理亮度调节，跳过其他长按检测
        }

        // 2. 基础长按（0.8秒）
        if (pressCount_ == 1 &&
            pressDuration >= BUTTON_LONG_PRESS_TIME) {
            if (!isLongPressHandled_) {
                isLongPressHandled_ = true;
                isAdjusting_ = true;
                increase_ = !increase_; // 每次长按切换增减方向
                LOG_INFO("按键%s: 基础长按（%dms），开始调节，方向: %s", getName(), BUTTON_LONG_PRESS_TIME, increase_ ? "增加" : "减少");
            }
            
            // 长按期间持续触发事件，控制调节速度
            if (currentTime - lastAdjustTime_ > 200) { // 每200ms触发一次调节
                lastAdjustTime_ = currentTime;
                triggerEvent(BUTTON_LONG_PRESS);
            }
        }

        // 3. 长按4秒提示（仅提示，不执行操作）
        if (pressCount_ == 1 &&
            pressDuration >= BUTTON_LONG_PRESS_4S_TIME &&
            pressDuration < BUTTON_LONG_PRESS_8S_TIME &&
            !isLongPress4sNotified_) {
            isLongPress4sNotified_ = true;
            LOG_INFO("按键%s: 长按4秒提示", getName());
        }

        // 4. 长按8秒（恢复出厂）
        if (pressCount_ == 1 &&
            pressDuration >= BUTTON_LONG_PRESS_8S_TIME &&
            !isLongPress8sHandled_) {
            isLongPress8sHandled_ = true;
            triggerEvent(BUTTON_LONG_PRESS_8S);
            LOG_INFO("按键%s: 长按8秒提示", getName());
            // pressCount_ = 0; // 消费此次按键
            // waitingSecondPress_ = false;
        }
    }

    // 单击/双击超时检测
    if (waitingSecondPress_ &&
        currentTime - lastReleaseTime_ > BUTTON_CLICK_INTERVAL) {
        // 超过点击间隔
        if (pressCount_ == 1) {
            // 第一次点击超时，触发单击
            triggerEvent(BUTTON_CLICK);
            LOG_INFO("按键%s: 单击", getName());
        } else if (pressCount_ == 2) {
            // 第二次点击超时，触发双击
            triggerEvent(BUTTON_DOUBLE_CLICK);
            LOG_INFO("按键%s: 双击", getName());
        }
        // 重置状态
        pressCount_ = 0;
        waitingSecondPress_ = false;
    }
}