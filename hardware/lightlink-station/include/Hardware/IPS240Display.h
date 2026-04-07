#ifndef IPS240DISPLAY_H
#define IPS240DISPLAY_H

#include <TFT_eSPI.h>
#include <ESP8266WiFi.h>
#include <ArduinoJson.h>

// ===================== IPS240 显示屏封装类 =====================
// 封装一个基于 240x240 TFT 显示屏的显示控制类，包括：
// - 时间/日期显示
// - 本地温湿度显示
// - 网络天气显示
// - 灯光状态和亮度条显示
// - 屏幕自动调光、自动熄灭
// ================================================================
class IPS240Display {
private:
    TFT_eSPI tft; // TFT 显示屏对象
    int brightness; // 当前亮度值(0-100)
    int preBrightness; // 上次亮度值，用于判断是否需要刷新
    int normalBrightness; // 正常亮度基准(默认70%)
    int dimmedBrightness; // 低亮模式亮度
    bool isScreenOn; // 屏幕是否开启
    bool isDimmed; // 是否处于低亮状态
    unsigned long lastOperationTime; // 上次操作时间(用于自动调光/熄灭)
    int currentLightMode; // 当前灯光模式
    const int backlightPin = 15; // 背光控制引脚(GPIO15)

    // 可配置的时间参数(单位：毫秒)
    unsigned long dimTime; // 屏幕进入低亮延迟时间
    unsigned long offTime; // 屏幕熄灭延迟时间
    unsigned long lastWifiIconUpdate = 0; // 上次WiFi图标更新显示时间

    /******************** 屏幕区域定义 ********************/
    // 所有坐标和尺寸都针对 240x240 分辨率优化

    // 日期显示区域
    const int DATE_X = 20; // 日期显示的 X 坐标
    const int DATE_Y = 12; // 日期显示的 Y 坐标

    // 时间显示区域
    const int TIME_X = 100; // 时间显示的 X 坐标
    const int TIME_Y = 12; // 时间显示的 Y 坐标

    //WiFi信号显示区域
    const int WIFI_X = 215;
    const int WIFI_Y = 22;

    // 本地温度显示区域
    const int TEMP_AREA_X = 20;
    const int TEMP_AREA_Y = 42;
    const int TEMP_AREA_WIDTH = 90;
    const int TEMP_AREA_HEIGHT = 50;

    // 网络天气温度显示区域
    const int WEATHER_AREA_X = 130;
    const int WEATHER_AREA_Y = 42;
    const int WEATHER_AREA_WIDTH = 90;
    const int WEATHER_AREA_HEIGHT = 50;

    // 湿度显示区域
    const int HUMIDITY_AREA_X = 20;
    const int HUMIDITY_AREA_Y = 95;
    const int HUMIDITY_AREA_WIDTH = 90;
    const int HUMIDITY_AREA_HEIGHT = 30;

    // 天气状况显示区域
    const int CONDITION_AREA_X = 120;
    const int CONDITION_AREA_Y = 95;
    const int CONDITION_AREA_WIDTH = 90;
    const int CONDITION_AREA_HEIGHT = 30;

    // 灯光开关状态显示区域
    const int LIGHT_SWITCH_AREA_X = 20;
    const int LIGHT_SWITCH_AREA_Y = 140;
    const int LIGHT_SWITCH_AREA_WIDTH = 200;
    const int LIGHT_SWITCH_AREA_HEIGHT = 25;

    // 亮度条显示区域
    const int BRIGHTNESS_BAR_X = 20;
    const int BRIGHTNESS_BAR_Y = 170;
    const int BRIGHTNESS_BAR_WIDTH = 170;
    const int BRIGHTNESS_BAR_HEIGHT = 18;
    const int BRIGHTNESS_TEXT_X = 195;
    const int BRIGHTNESS_TEXT_Y = 170;

    // 模式按钮显示区域
    const int MODE_BUTTONS_Y = 200;
    const int MODE_BUTTONS_WIDTH = 60;
    const int MODE_BUTTONS_HEIGHT = 30;
    const int MODE_BUTTONS_GAP = 10;

    /******************** 自定义颜色定义 ********************/
    const uint16_t TFT_LIGHT_BLUE = 0x5D9B; // 浅蓝色 - 卡片背景和进度条
    const uint16_t TFT_LIGHT_GREEN = 0x3666; // 浅绿色 - 暂未使用
    const uint16_t TFT_LIGHT_GRAY = 0x9CD3; // 浅灰色 - 未选中按钮、进度条背景
    const uint16_t TFT_DARK_TEXT = 0x0000; // 深色文字 (黑色)
    const uint16_t TFT_LIGHT_TEXT = 0xFFFF; // 浅色文字 (白色)
    const uint16_t TFT_BACKGROUND = 0xEF5D; // 背景色(浅米色)

    /******************** 私有方法 ********************/
    void drawThermometerIcon(int x, int y); // 绘制温度图标
    void drawCloudIcon(int x, int y); // 绘制云图标
    void drawDropletIcon(int x, int y); // 绘制水滴图标
    void drawBrightnessIcon(int x, int y); // 绘制亮度图标
    void calculateDimmedBrightness(); // 根据 normalBrightness 计算低亮值
    void drawThickLine(int x0, int y0, int x1, int y1, int thickness, uint16_t color);

public:
    /******************** 构造与析构 ********************/
    // 构造函数：可设置默认亮度和自动调光/熄灭延迟
    IPS240Display(int normalBright = 70,
                  unsigned long dimTimeMs = 60000,
                  unsigned long offTimeMs = 120000);

    ~IPS240Display();

    /******************** 初始化 ********************/
    void initDisplay(); // 初始化屏幕

    /******************** 自动休眠/调光 ********************/
    void checkAutoDimAndOff(); // 检查并执行自动调光/熄灭
    void resetInactivityTimer(); // 重置操作计时器（用户操作唤醒屏幕）
    void Screen_Loop();

    /******************** 时间参数配置 ********************/
    void setDimTime(unsigned long ms); // 设置低亮延迟时间
    void setOffTime(unsigned long ms); // 设置熄灭延迟时间

    /******************** 显示更新方法 ********************/
    void updateText(const String &text);

    void updateDate(const String &dateStr); // 更新日期显示
    void updateTime(const String &timeStr); // 更新时间显示
    void updateTemperature(float temp); // 更新本地温度
    void updateHumidity(float humi); // 更新湿度
    void updateWeatherTemperature(float temp); // 更新网络天气温度
    void updateWeatherCondition(String &condition); // 更新天气状况描述
    void updateLightStatus(bool on); // 更新灯光开关状态
    void updateLightBrightness(int brightness); // 更新灯光亮度
    void updateLightMode(int mode); // 更新灯光模式显示
    void updateWifiStatus(int status, int size = 18); // status: 0=断网,1=1格,2=2格,3=满格

    /******************** 亮度控制 ********************/
    void setBrightness(uint8_t value); // 设置当前屏幕亮度 (0~100)
    int getNormalBrightness(); // 获取正常亮度基准
    bool isScreenActive(); // 判断屏幕是否处于开启状态

    unsigned long getDimTime(); // 获取低亮延迟时间(毫秒)
    unsigned long getOffTime(); // 获取熄灭延迟时间(毫秒)
    String getScreenInfoJson();

    std::function<void(const String &)> onStatusChanged;
};

#endif // IPS240DISPLAY_H
