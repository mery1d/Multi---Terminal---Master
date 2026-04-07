#ifndef BUTTON_H
#define BUTTON_H

#include <Arduino.h>

// 按键检测核心参数
#define BUTTON_DEBOUNCE_TIME       50       // 消抖时间
#define BUTTON_CLICK_INTERVAL      300      // 双击间隔时间
#define BUTTON_LONG_PRESS_TIME     800      // 基础长按判定时间（0.8秒）
#define BUTTON_LONG_PRESS_4S_TIME  4000     // 长按4秒判定时间
#define BUTTON_LONG_PRESS_8S_TIME  8000     // 长按8秒判定时间

// 定义按钮事件类型
enum ButtonEvent {
    BUTTON_CLICK,         // 单击
    BUTTON_DOUBLE_CLICK,  // 双击
    BUTTON_TRIPLE_CLICK,   // 三击
    BUTTON_LONG_PRESS,    // 基础长按（0.8秒）
    BUTTON_DOUBLE_LONG,   // 双击后长按
    BUTTON_RELEASE,       // 按键释放
    BUTTON_LONG_PRESS_4S, // 4-8秒内松开（配网）
    BUTTON_LONG_PRESS_8S  // 长按8秒（恢复出厂）
};

// 按键回调函数类型
typedef void (*ButtonCallback)(ButtonEvent);

// 双按键事件类型
enum BothButtonEvent {
    BOTH_BUTTONS_LONG_PRESS  // 双按键同时长按
};

// 双按键事件回调函数类型
typedef void (*BothButtonCallback)(BothButtonEvent);

/**
 * 按键类
 */
class Button {
public:
    /**
     * 构造函数
     * @param pin 按键引脚，默认D1
     * @param name 按键名字，可传可不传，不传则使用引脚作为名字
     */
    explicit Button(int pin, const char* name = nullptr);
    
    /**
     * 初始化按键
     */
    void init();
    
    /**
     * 扫描按键状态（需要在loop中调用）
     */
    void scan();
    
    /**
     * 设置按键事件回调函数
     * @param callback 回调函数指针
     */
    void setCallback(ButtonCallback callback);
    
    /**
     * 获取当前按键引脚
     * @return 按键引脚
     */
    int getPin() const;
    
    /**
     * 获取当前按键名字
     * @return 按键名字
     */
    const char* getName() const;
    
    /**
     * 获取当前增减方向
     * @return true表示增加，false表示减少
     */
    bool getIncrease() const;
    
    /**
     * 获取当前按键状态
     * @return 当前按键状态（LOW表示按下，HIGH表示释放）
     */
    int getCurrentState() const;
    
    /**
     * 设置事件屏蔽状态
     * @param suppressed true表示屏蔽事件，false表示允许事件
     */
    void setEventSuppressed(bool suppressed);
    
    /**
     * 获取事件屏蔽状态
     * @return true表示事件被屏蔽，false表示事件允许触发
     */
    bool isEventSuppressed() const;
    
private:
    int pin_;  // 按键引脚
    const char* name_;  // 按键名字
    ButtonCallback callback_;  // 回调函数
    bool eventSuppressed_;  // 事件屏蔽标志，true表示屏蔽事件
    
    // 按键状态
    unsigned long lastPressTime_;
    unsigned long lastReleaseTime_;
    unsigned long stateChangeTime_;
    unsigned long lastAdjustTime_;
    
    int pressCount_;
    bool lastState_;
    bool currentState_;
    bool isLongPressHandled_;
    bool isLongPress4sNotified_;
    bool isLongPress4sHandled_;
    bool isLongPress8sHandled_;
    bool waitingSecondPress_;
    bool isAdjusting_;
    bool increase_;
    
    /**
     * 触发按键事件
     * @param event 事件类型
     */
    void triggerEvent(ButtonEvent event);
};

#endif