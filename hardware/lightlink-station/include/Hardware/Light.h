#ifndef Light_H
#define Light_H

#include <ArduinoJson.h>

// Light颜色模式枚举
enum LightColorMode {
    MODE_Light1 = 1, // 仅第一盏灯亮（夜间模式）
    MODE_Light2 = 2, // 仅第二盏灯亮（阅读模式）
    MODE_BOTH = 3 // 两盏灯同时亮（白天模式）
};

class LightController {
public:
    bool isOn; // 总开关状态
private:
    // 引脚定义（只读，构造函数初始化）
    const int Light1_PIN;
    const int Light2_PIN;

    // 状态变量
    int PwmValue; // 当前PWM亮度值（0-256）
    int BrightnessPercent; // 亮度百分比（0-100）
    LightColorMode Mode; // 当前模式（关灯后保留）
    bool isOn1; // 第一盏灯开关状态
    bool isOn2; // 第二盏灯开关状态

    // 辅助函数：百分比转PWM值
    int mapBrightnessPercent(int percent);

public:
    // 构造函数：默认参数初始化
    LightController(int pin1 = 4, int pin2 = 12,
                    LightColorMode mode = MODE_BOTH,
                    int initBrightness = 50);

    // 初始化Light引脚
    void init();

    // 开灯（恢复上次模式和亮度）
    void turnOn();

    // 关灯（保留模式和亮度参数）
    void turnOff();

    // 切换颜色模式（实时生效，关灯时仅更新参数）
    void setColorMode(LightColorMode mode);

    // 通过PWM值调节亮度
    void setBrightness(int brightness);

    // 通过百分比调节亮度
    void setBrightnessPercent(int percent);

    // 获取当前亮度的PWM值
    int getCurrentBrightness();

    // 获取当前亮度的百分比
    int getCurrentBrightnessPercent();

    // 获取总开关状态
    bool isLightOn();

    // 获取第一盏灯开关状态
    bool isLight1On();

    // 获取第二盏灯开关状态
    bool isLight2On();

    // 回调函数（由外部注册）
    std::function<void(const String &)> onStatusChanged;

    // ⚡ 获取当前状态（JSON字符串）
    String getCurrentStatusJson();

    // 获取当前模式（无论灯是否开启）
    LightColorMode getCurrentMode();
};

#endif // Light_H
