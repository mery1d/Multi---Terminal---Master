

// 按键管理器模块日志配置
#define LOG_MODULE_NAME "BUTTON_MANAGER"
#define LOG_MODULE_DISABLE 0  // 修复：启用模块日志

#include <Arduino.h>
#include "Hardware/ButtonManager.h"
#include "Log/LogUtil.h"

/**
 * 默认构造函数
 */
ButtonManager::ButtonManager() : 
    bothPressStartTime_(0),
    bothButtonsLongPressHandled_(false),
    bothButtonsPressed_(false),
    bothButtonsLongPressTime_(3000), // 默认3秒
    bothButtonsCallback_(nullptr) {
}

/**
 * 初始化按键管理器
 */
void ButtonManager::init(const std::vector<int>& pins) {
    buttons_.clear();
    for (size_t i = 0; i < pins.size(); i++) {
        addButton(pins[i]);
    }
    
    // 初始化双按键长按检测相关变量
    bothPressStartTime_ = 0;
    bothButtonsLongPressHandled_ = false;
    bothButtonsPressed_ = false;
    bothButtonsLongPressTime_ = 3000; // 默认3秒
    bothButtonsCallback_ = nullptr;
    
    LOG_INFO("按键管理器初始化完成，共管理 %d 个按键", buttons_.size());
}

/**
 * 添加单个按键
 */
void ButtonManager::addButton(int pin) {
    buttons_.emplace_back(pin);
    Button& button = buttons_.back();
    button.init();
    LOG_INFO("添加按键，引脚: %d，总按键数: %d", pin, buttons_.size());
}

/**
 * 扫描所有按键状态
 */
void ButtonManager::scan() {
    if (buttons_.size() < 2) {
        // 如果按键数量不足2个，直接扫描所有按键
        for (size_t i = 0; i < buttons_.size(); i++) {
            buttons_[i].scan();
        }
        return;
    }
    
    unsigned long currentTime = millis();
    bool isButton1Pressed = (buttons_[0].getCurrentState() == LOW);
    bool isButton2Pressed = (buttons_[1].getCurrentState() == LOW);
    
    // 双按键同时长按检测逻辑
    if (isButton1Pressed && isButton2Pressed) {
        if (!bothButtonsPressed_) {
            // 双按键同时开始按下
            bothButtonsPressed_ = true;
            bothPressStartTime_ = currentTime;
            bothButtonsLongPressHandled_ = false;
            LOG_INFO("双按键同时按下，开始计时");
            
            // 立即屏蔽单个按键的事件，防止长按调节功能触发
            for (size_t i = 0; i < buttons_.size(); i++) {
                buttons_[i].setEventSuppressed(true);
            }
        } else {
            // 双按键持续按下，检查长按时间
            if (currentTime - bothPressStartTime_ >= bothButtonsLongPressTime_ && !bothButtonsLongPressHandled_) {
                bothButtonsLongPressHandled_ = true;
                LOG_INFO("双按键同时长按%d秒 - 触发特殊功能", bothButtonsLongPressTime_ / 1000);
                
                // 调用双按键长按回调函数
                if (bothButtonsCallback_) {
                    bothButtonsCallback_(BOTH_BUTTONS_LONG_PRESS);
                }
            }
        }
    } else {
        // 任一按键释放
        if (bothButtonsPressed_) {
            LOG_INFO("双按键释放");
            
            // 恢复单个按键的事件触发
            for (size_t i = 0; i < buttons_.size(); i++) {
                buttons_[i].setEventSuppressed(false);
            }
        }
        
        // 重置双按键状态
        bothButtonsPressed_ = false;
        bothButtonsLongPressHandled_ = false;
    }
    
    // 扫描所有按键
    for (size_t i = 0; i < buttons_.size(); i++) {
        buttons_[i].scan();
    }
}

/**
 * 设置指定按键的回调函数
 */
void ButtonManager::setCallback(int index, ButtonCallback callback) {
    if (index >= 0 && index < buttons_.size()) {
        buttons_[index].setCallback(callback);
        LOG_INFO("设置按键%d的回调函数，引脚: %d", index, buttons_[index].getPin());
    } else {
        LOG_ERROR("按键索引%d超出范围，总按键数: %d", index, buttons_.size());
    }
}

/**
 * 设置所有按键的通用回调函数
 */
void ButtonManager::setAllCallbacks(ButtonCallback callback) {
    for (size_t i = 0; i < buttons_.size(); i++) {
        buttons_[i].setCallback(callback);
    }
    LOG_INFO("为所有 %d 个按键设置通用回调函数", buttons_.size());
}

/**
 * 获取指定按键对象
 */
Button& ButtonManager::getButton(int index) {
    if (index >= 0 && index < buttons_.size()) {
        return buttons_[index];
    }
    LOG_ERROR("按键索引%d超出范围，返回第一个按键", index);
    return buttons_[0];
}

/**
 * 获取按键数量
 */
size_t ButtonManager::getButtonCount() const {
    return buttons_.size();
}

/**
 * 检查双按键是否同时按下
 */
bool ButtonManager::isBothButtonsPressed() const {
    return bothButtonsPressed_;
}

/**
 * 设置双按键长按的时间阈值
 */
void ButtonManager::setBothButtonsLongPressTime(unsigned long time) {
    bothButtonsLongPressTime_ = time;
}

/**
 * 设置双按键事件回调函数
 */
void ButtonManager::setBothButtonsCallback(BothButtonCallback callback) {
    bothButtonsCallback_ = callback;
    LOG_INFO("双按键事件回调函数已设置");
}