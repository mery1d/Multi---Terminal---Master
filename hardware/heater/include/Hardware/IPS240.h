#ifndef IPS240_H
#define IPS240_H

#include <TFT_eSPI.h>
#include <ArduinoJson.h>

// ===================== IPS240 显示屏封装类 =====================
// 封装一个基于 240x240 TFT 显示屏的显示控制类，包括：
// - 时间/日期显示
// - 本地温湿度显示
// - 网络天气显示
// - 炉子状态和温度条显示
// - 屏幕自动调光、自动熄灭
// ================================================================
class IPS240 {
private:
    TFT_eSPI tft; // TFT 显示屏对象
    int brightness; // 当前亮度值(0-100)
    int preBrightness; // 上次亮度值，用于判断是否需要刷新
    int normalBrightness; // 正常亮度基准(默认70%)
    int dimmedBrightness; // 低亮模式亮度
    bool isScreenOn; // 屏幕是否开启
    bool isDimmed; // 是否处于低亮状态
    unsigned long lastOperationTime; // 上次操作时间(用于自动调光/熄灭)
    int currentSTOVEMode; // 当前炉子模式
    const int backSTOVEPin = 1; // 炉子背光控制引脚(GPIO1)  // 仅注释补充说明，引脚变量名保留原定义
    
    // 当前界面状态信息（用于在全屏文字和主界面之间切换时恢复）
    bool currentSTOVEStatus; // 当前炉子开关状态
    int currentSTOVEtemperature; // 当前炉子温度
    float currentTemperature; // 当前本地温度
    float currentHumidity; // 当前湿度
    float currentWeatherTemperature; // 当前网络天气温度
    String currentWeatherCondition; // 当前天气状况
    String currentDate; // 当前日期
    String currentTime; // 当前时间
    int currentWifiStatus; // 当前WiFi状态
    bool isFullScreenText; // 当前是否显示全屏文本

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

    // 炉子开关状态显示区域  // 核心修改：将“灯光”改为“炉子”
    const int STOVE_SWITCH_AREA_X = 20;
    const int STOVE_SWITCH_AREA_Y = 140;
    const int STOVE_SWITCH_AREA_WIDTH = 200;
    const int STOVE_SWITCH_AREA_HEIGHT = 25;

    // 炉子温度条显示区域  // 核心修改：将“温度条”明确为“炉子温度条”
    const int TEMP_BAR_X = 20;
    const int TEMP_BAR_Y = 170;
    const int TEMP_BAR_WIDTH = 170;
    const int TEMP_BAR_HEIGHT = 18;
    const int TEMP_TEXT_X = 195;
    const int TEMP_TEXT_Y = 170;

    // 炉子模式按钮显示区域  // 核心修改：将“模式按钮”明确为“炉子模式按钮”
    const int MODE_BUTTONS_Y = 200;
    const int MODE_BUTTONS_WIDTH = 60;
    const int MODE_BUTTONS_HEIGHT = 30;
    const int MODE_BUTTONS_GAP = 10;

    // /******************** 自定义颜色定义 ********************/
    // const uint16_t TFT_STOVE_BLUE = 0x5D9B; // 浅蓝色 - 卡片背景和进度条
    // const uint16_t TFT_STOVE_GREEN = 0x3666; // 浅绿色 - 暂未使用
    // const uint16_t TFT_STOVE_GRAY = 0x9CD3; // 浅灰色 - 未选中按钮、进度条背景
    // const uint16_t TFT_DARK_TEXT = 0x0000; // 深色文字 (黑色)
    // const uint16_t TFT_STOVE_TEXT = 0xFFFF; // 浅色文字 (白色)
    // const uint16_t TFT_BACKGROUND = 0xEF5D; // 背景色(浅米色)

    // /******************** 自定义颜色定义（暖色调版）********************/
    // const uint16_t TFT_STOVE_BLUE = 0xFD20;  // 暖橙色（替代原浅蓝色）- 卡片背景和进度条（主色调）
    // const uint16_t TFT_STOVE_GREEN = 0xFFE0; // 浅黄色（替代原浅绿色）- 可用于高亮元素、选中状态
    // const uint16_t TFT_STOVE_GRAY = 0x9A40;  // 浅棕色（替代原浅灰色）- 未选中按钮、进度条背景
    // const uint16_t TFT_DARK_TEXT = 0x1004;   // 深棕色（替代原纯黑）- 深色文字（更柔和暖调）
    // const uint16_t TFT_STOVE_TEXT = 0xFFFF;  // 纯白色（保持不变）- 浅色文字（确保暖色背景上可读性）
    // const uint16_t TFT_BACKGROUND = 0xFFF8;  // 米白色（暖调基底）- 背景色（比原浅米色更温润）


    // /******************** 自定义颜色定义（暖栗暖绒版）********************/
    // const uint16_t TFT_STOVE_BLUE = 0xD860;  // 暖栗色（主色调）- 卡片背景、进度条主体
    // // RGB(195, 115, 75) → 565格式0xD860，低饱和暖棕，替代原浅蓝
    // const uint16_t TFT_STOVE_GREEN = 0xFBD0; // 暖绒色（高亮色）- 选中状态、重点交互元素
    // // RGB(252, 230, 205) → 565格式0xFBD0，柔和暖米色，替代原浅绿
    // const uint16_t TFT_STOVE_GRAY = 0xA650;  // 浅咖色（中性色）- 未选中按钮、进度条背景
    // // RGB(170, 105, 65) → 565格式0xA650，与主色调同系且有层次
    // const uint16_t TFT_DARK_TEXT = 0x3800;   // 深栗色（深色文字）- 常规文字显示
    // // RGB(55, 35, 20) → 565格式0x3800，暖调深棕，比纯黑更柔和
    // const uint16_t TFT_STOVE_TEXT = 0xFFFC;  // 奶白色（浅色文字）- 暖色背景上的文字
    // // RGB(255, 255, 245) → 565格式0xFFFC，弱化纯白冷调，提升温润感
    // const uint16_t TFT_BACKGROUND = 0xFFF0;  // 浅绒白（基底色）- 整体背景
    // // RGB(255, 248, 240) → 565格式0xFFF0，贴近羊绒质感，不刺眼

    /******************** 自定义颜色定义（清透冷灰蓝版）********************/
    const uint16_t TFT_STOVE_BLUE = 0x4410;  // 冷雾蓝（主色调）- 卡片背景、进度条主体
    // RGB(65, 125, 180) → 565格式0x4410，低饱和冷蓝，替代原暖调主色
    const uint16_t TFT_STOVE_GREEN = 0x87E0; // 薄荷青（高亮色）- 选中状态、重点交互元素
    // RGB(125, 200, 210) → 565格式0x87E0，柔和冷调高亮，替代原暖黄
    const uint16_t TFT_STOVE_GRAY = 0x8410;  // 浅冷灰（中性色）- 未选中按钮、进度条背景
    // RGB(125, 135, 145) → 565格式0x8410，低饱和冷灰，适配冷调体系
    const uint16_t TFT_DARK_TEXT = 0x001F;   // 深海蓝（深色文字）- 常规文字显示
    // RGB(0, 20, 45) → 565格式0x001F，比纯黑更柔和，贴合冷调
    const uint16_t TFT_STOVE_TEXT = 0xFFFF;  // 冷纯白（浅色文字）- 冷色背景上的文字
    // 保持纯白，在冷蓝/冷灰背景上可读性最优
    const uint16_t TFT_BACKGROUND = 0xF7FE;  // 冰川白（基底色）- 整体背景
    // RGB(245, 250, 255) → 565格式0xF7FE，微冷调浅白，不刺眼





    /******************** 私有方法 ********************/
    void drawThermometerIcon(int x, int y); // 绘制温度图标
    void drawCloudIcon(int x, int y); // 绘制云图标
    void drawDropletIcon(int x, int y); // 绘制水滴图标
    void drawBrightnessIcon(int x, int y); // 绘制亮度图标
    void calculateDimmedBrightness(); // 根据 normalBrightness 计算低亮值
    void drawThickLine(int x0, int y0, int x1, int y1, int thickness, uint16_t color);

    // 绘制所有图标（包括温度、云、水滴、亮度）
    void drawAllIcons();

public:
    /******************** 构造与析构 ********************/
    // 构造函数：可设置默认亮度和自动调光/熄灭延迟
    IPS240(int normalBright = 70,
                  unsigned long dimTimeMs = 300000,
                  unsigned long offTimeMs = 600000);

    ~IPS240();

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
    void updateText(const String &text); // 保持兼容性，内部调用showTextScreen
    // 显示全屏文本
    void showFullScreenText(const String &text, uint16_t textColor = TFT_WHITE, uint16_t bgColor = TFT_BLACK, int textSize = 3);
    void showMainScreen(); // 显示完整主界面

    void updateDate(const String &dateStr); // 更新日期显示
    void updateTime(const String &timeStr); // 更新时间显示
    void updateTemperature(float temp); // 更新本地温度
    void updateHumidity(float humid); // 更新湿度
    void updateWeatherTemperature(float temp); // 更新网络天气温度
    void updateWeatherCondition(String &condition); // 更新天气状况描述
    void updateSTOVEStatus(bool on); // 更新炉子开关状态  // 核心修改：注释明确为“炉子”
    void updateSTOVEtemperature(int actualTemp, int presetTemp); // 更新炉子温度显示（实际温度和预设温度）
    void updateSTOVEMode(int mode); // 更新炉子模式显示  // 核心修改：注释明确为“炉子”
    void updateWifiStatus(int status, int size = 18); // status: 0=断网,1=1格,2=2格,3=满格
    // 显示警告信息
    void showWarning(const String &warningText);

    /******************** 亮度控制 ********************/
    void setBrightness(uint8_t value); // 设置当前屏幕亮度 (0~100)
    int getNormalBrightness(); // 获取正常亮度基准
    bool isScreenActive(); // 判断屏幕是否处于开启状态

    unsigned long getDimTime(); // 获取低亮延迟时间(毫秒)
    unsigned long getOffTime(); // 获取熄灭延迟时间(毫秒)
    String getScreenInfoJson();

    std::function<void(const String &)> onStatusChanged;
};

#endif // IPS240_H