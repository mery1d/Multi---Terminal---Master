#ifndef KEY_H
#define KEY_H
#include "Hardware/Light.h"
#include "Hardware/IPS240Display.h"

// 按键检测核心参数
#define DEBOUNCE_TIME       50       // 消抖时间
#define CLICK_INTERVAL      300      // 双击间隔时间
#define LONG_PRESS_TIME     800      // 基础长按判定时间（0.8秒）
#define LONG_PRESS_4S_TIME  4000     // 长按4秒判定时间
#define LONG_PRESS_8S_TIME  8000     // 长按8秒判定时间

// 定义按钮事件类型
enum ButtonEvent {
    BUTTON_CLICK,         // 单击
    BUTTON_DOUBLE_CLICK,  // 双击
    BUTTON_LONG_PRESS,    // 基础长按（0.8秒）
    BUTTON_DOUBLE_LONG,   // 双击后长按
    BUTTON_RELEASE,       // 按键释放
    BUTTON_LONG_PRESS_4S, // 4-8秒内松开（配网）
    BUTTON_LONG_PRESS_8S  // 长按8秒（恢复出厂）
};

void Keys_Init(LightController* Light, IPS240Display* IPS);
void Keys_Scan();
void setButtonCallback(unsigned char index, void (*callback)(ButtonEvent));

#endif
