#ifndef BUTTON_MANAGER_H
#define BUTTON_MANAGER_H

#include <Arduino.h>
#include <vector>
#include "Hardware/Input/Button.h"

/**
 * 按键管理器类
 * 支持管理多个按键，根据传入的引脚参数数量自动创建对应数量的按键
 */
class ButtonManager {
public:
    /**
     * 默认构造函数
     */
    ButtonManager();
    
    /**
     * 可变参数构造函数
     * @param pins 按键引脚列表
     */
    template<typename... Args>
    ButtonManager(Args... pins) {
        init(std::vector<int>{static_cast<int>(pins)...});
    }
    
    /**
     * 初始化按键管理器
     * @param pins 按键引脚列表
     */
    void init(const std::vector<int>& pins);
    
    /**
     * 初始化单个按键
     * @param pin 按键引脚
     */
    void addButton(int pin);
    
    /**
     * 扫描所有按键状态
     */
    void scan();
    
    /**
     * 设置指定按键的回调函数
     * @param index 按键索引
     * @param callback 回调函数
     */
    void setCallback(int index, ButtonCallback callback);
    
    /**
     * 设置所有按键的通用回调函数
     * @param callback 回调函数
     */
    void setAllCallbacks(ButtonCallback callback);
    
    /**
     * 获取指定按键对象
     * @param index 按键索引
     * @return 按键对象引用
     */
    Button& getButton(int index);
    
    /**
     * 获取按键数量
     * @return 按键数量
     */
    size_t getButtonCount() const;
    
    /**
     * 检查双按键是否同时按下
     * @return true表示双按键同时按下，false表示否
     */
    bool isBothButtonsPressed() const;
    
    /**
     * 设置双按键长按的时间阈值
     * @param time 长按时间阈值（毫秒）
     */
    void setBothButtonsLongPressTime(unsigned long time);
    
    /**
     * 设置双按键事件回调函数
     * @param callback 回调函数
     */
    void setBothButtonsCallback(BothButtonCallback callback);
    
private:
    std::vector<Button> buttons_;  // 按键对象列表
    BothButtonCallback bothButtonsCallback_;  // 双按键事件回调函数
    
    // 双按键同时长按检测相关变量
    unsigned long bothPressStartTime_;  // 双按键同时按下的开始时间
    bool bothButtonsLongPressHandled_;  // 双按键长按事件是否已处理
    bool bothButtonsPressed_;  // 双按键是否同时按下
    unsigned long bothButtonsLongPressTime_;  // 双按键同时长按的时间阈值（默认3秒）
};

#endif