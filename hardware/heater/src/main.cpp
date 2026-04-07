/* ===================== 头文件导入 ===================== */
// 系统和工具
#include <../include/Log/LogUtil.h>

// 硬件抽象层
#include <../include/Hardware/IPS240.h>
#include <../include/Hardware/ButtonManager.h>
#include <../include/Hardware/IRCtrl.h>
#include <../include/Hardware/PirSensor.h>
#include <../include/Hardware/GasSensor.h>
#include <../include/Hardware/Buzzer.h>
#include <../include/Hardware/HeatingVentilation.h>
#include <../include/Hardware/DHT11Sensor.h>
#include <../include/Hardware/SmartTemperatureController.h>

// 回调函数
#include <../src/Callback/IRCallbacks.h>
#include <../src/Callback/SmartTemperatureButtonCallbacks.h>
#include <../src/Callback/SensorCallbacks.h>
#include <../src/Callback/PirCallbacks.h>

/* ===================== 硬件对象定义 ===================== */
// 显示和用户界面
IPS240 IPS;

// 输入设备
IRKey ir(6);                      // 红外遥控器（引脚6）
ButtonManager buttons(36, 37, 38, 39);  // 物理按键（引脚36,37,38,39）
PirSensor pir(21);                // PIR人体检测传感器（引脚21）

// 传感器
GasSensor gasSensor;              // 烟雾/气体传感器
DHT11Sensor environmentDHT11(4);  // 环境温湿度传感器（引脚4）
DHT11Sensor stoveDHT11(5);        // 炉子温湿度传感器（引脚5）

// 执行器
Buzzer buzzer;                    // 蜂鸣器
HeatingVentilation hvac;          // 加热通风控制模块

// 智能温度控制模块
SmartTemperatureController smartTempController(&hvac, &environmentDHT11, &stoveDHT11);

// 网络和时间服务
#include <../include/Network/WiFiProvision.h>
#include <../include/Network/WeatherTimeService.h>
#include <../include/Network/APControl.h>

// 前向声明
struct WeatherData;

// 天气API配置（需要替换为真实的API Key）
#define WEATHER_API_KEY "your_weather_api_key"
#define WEATHER_CITY "beijing"
#define WEATHER_HOST "api.openweathermap.org"

// 天气时间服务
WeatherTimeService *weatherTimeService = nullptr;



/* ===================== 模块独立初始化 ===================== */

void setup() {
    /* ===================== 系统基础初始化 ===================== */
    // 初始化日志系统（包含串口初始化）
    LogBackend::init();
    LOG_INFO_MODULE("SYSTEM", "系统启动中...");
    
    /* ===================== 显示和用户界面初始化 ===================== */
    IPS.initDisplay();
    IPS.setBrightness(15);
    LOG_INFO_MODULE("SYSTEM", "显示模块初始化完成");
    
    /* ===================== 输入设备初始化 ===================== */
    // 红外遥控器 - 注册回调函数
    ir.begin();
    
    // 注册所有按键的回调函数
    ir.onKey(IR_KEY_0, on0);
    ir.onKey(IR_KEY_1, on1);
    ir.onKey(IR_KEY_2, on2);
    ir.onKey(IR_KEY_3, on3);
    ir.onKey(IR_KEY_4, on4);
    ir.onKey(IR_KEY_5, on5);
    ir.onKey(IR_KEY_6, on6);
    ir.onKey(IR_KEY_7, on7);
    ir.onKey(IR_KEY_8, on8);
    ir.onKey(IR_KEY_9, on9);
    ir.onKey(IR_KEY_STAR, onStar);
    ir.onKey(IR_KEY_HASH, onHash);
    ir.onKey(IR_KEY_UP, onUp);
    ir.onKey(IR_KEY_DOWN, onDown);
    ir.onKey(IR_KEY_LEFT, onLeft);   // 左方向键 - 模式切换
    ir.onKey(IR_KEY_RIGHT, onRight); // 右方向键 - 模式切换
    ir.onKey(IR_KEY_OK, onOk);
    
    LOG_INFO_MODULE("SYSTEM", "红外遥控器初始化完成，所有按键回调函数已注册");
    
    // 物理按键 - 注册智能温度控制回调函数
    buttons.setCallback(0, onPowerButton);     // 引脚36: 电源开关
    buttons.setCallback(1, onModeButton);      // 引脚37: 模式切换
    buttons.setCallback(2, onIncreaseButton);  // 引脚38: 加温/加档
    buttons.setCallback(3, onDecreaseButton);  // 引脚39: 减温/减档
    LOG_INFO_MODULE("SYSTEM", "物理按键回调函数注册完成");
    
    /* ===================== 传感器初始化 ===================== */
    // 人体检测传感器 - 注册回调函数
    pir.begin();
    pir.onMotion(onHumanEnter);    // 检测到人体时
    pir.onLeave(onHumanLeave);      // 检测到人体离开时
    LOG_INFO_MODULE("SYSTEM", "PIR人体检测传感器初始化完成，回调函数已注册");
    
    // 温湿度传感器
    environmentDHT11.begin();  // 环境温湿度传感器
    stoveDHT11.begin();        // 炉子温湿度传感器
    LOG_INFO_MODULE("SYSTEM", "温湿度传感器初始化完成");
    
    // 烟雾/气体传感器 - 注册回调函数
    gasSensor.init();
    gasSensor.setCallback(onGasEvent); // 注册烟雾检测回调
    LOG_INFO_MODULE("SYSTEM", "烟雾传感器初始化完成，回调函数已注册");
    
    /* ===================== 执行器初始化 ===================== */
    // 蜂鸣器
    buzzer.init();
    buzzer.setEnabled(true);  // 启用蜂鸣器
        buzzer.setVolume(50);    // 设置音量到50%
        LOG_INFO_MODULE("SYSTEM", "蜂鸣器初始化完成，音量设置为50%");
    
    // 加热通风模块
    hvac.init();
    LOG_INFO_MODULE("SYSTEM", "加热通风模块初始化完成");
    
    // 智能温度控制模块
    smartTempController.init();
    smartTempController.setCallback(onSmartTemperatureEvent); // 注册温度控制器事件回调
    LOG_INFO_MODULE("SYSTEM", "智能温度控制模块初始化完成，回调函数已注册");
    
    /* ===================== 网络和时间服务初始化 ===================== */
    // 初始化WiFi配网服务
    WiFiProvision::getInstance()->begin();
    LOG_INFO_MODULE("SYSTEM", "WiFi配网服务初始化完成");
    
    // 初始化天气时间服务
    weatherTimeService = new WeatherTimeService("", "", WEATHER_HOST, WEATHER_API_KEY, WEATHER_CITY);
    weatherTimeService->begin();
    LOG_INFO_MODULE("SYSTEM", "天气时间服务初始化完成");
    
    // 初始化AP控制模式（默认不启动，仅注册回调）
    
    // 设置AP控制回调函数
    apControl.onControlCommand = [](uint8_t temp, uint8_t fanSpeed, bool power) {
        if (power) {
            smartTempController.setPower(true);
            smartTempController.setTargetTemperature(temp);
            hvac.setFanSpeed(fanSpeed);
        } else {
            smartTempController.setPower(false);
        }
    };
    
    apControl.onGetStatus = []() {
        DynamicJsonDocument doc(1024);
        doc["power"] = smartTempController.isPowerOn();
        doc["heater"] = hvac.isHeaterOn();
        doc["fan"] = hvac.isFanOn();
        doc["currentTemp"] = environmentDHT11.getTemperature();
        doc["targetTemp"] = smartTempController.getTargetTemperature();
        doc["fanSpeed"] = hvac.getFanSpeed();
        
        // 修复模式字符串
        SmartTemperatureMode mode = smartTempController.getMode();
        String modeStr;
        switch(mode) {
            case SMART_MODE_ECO: modeStr = "节能";
            case SMART_MODE_SLEEP: modeStr = "睡眠";
            case SMART_MODE_HEAT: modeStr = "加热";
            case SMART_MODE_AUTO: modeStr = "自动";
            default: modeStr = "手动";
        }
        doc["mode"] = modeStr;
        
        // 修复传感器方法调用
        doc["gasLevel"] = gasSensor.getVoltage();
        doc["personDetected"] = (pir.getLevel() == HIGH);
        doc["isAlarmActive"] = gasSensor.isGasDetected();
        
        String json;
        serializeJson(doc, json);
        return json;
    };
    
    LOG_INFO_MODULE("SYSTEM", "AP控制模式已初始化（默认未启动），长按4秒电源键可进入AP模式");
    
    /* ===================== 模块独立启动完成 ===================== */
    LOG_INFO_MODULE("SYSTEM", "所有模块初始化完成 - 独立运行模式");
    LOG_INFO_MODULE("SYSTEM", "各模块现在将独立运行，无回调函数连接");
}

void loop() {
    /* ===================== 核心硬件循环 ===================== */
    // 显示和用户界面
    IPS.Screen_Loop();
    
    // 输入设备
    ir.loop();
    buttons.scan();
    
    // 传感器
    pir.loop();
    gasSensor.loop();
    
    /* ===================== 网络服务 ===================== */
    // WiFi配网服务
    WiFiProvision::getInstance()->loop();
    
    // 天气时间服务
    if (weatherTimeService) {
        weatherTimeService->WeatherTimeServiceLoop();
        
        // 当WiFi连接成功后，更新时间和天气到屏幕
        if (WiFiProvision::getInstance()->isWiFiConnected()) {
            static bool timeSynced = false;
            static bool weatherSynced = false;
            
            // 更新时间（每秒更新）
            if (weatherTimeService->isTimeSynced()) {
                String timeStr = weatherTimeService->getTimeStr();
                String dateStr = weatherTimeService->getDateStr();
                
                // 首次同步时更新日期
                if (!timeSynced) {
                    IPS.updateDate(dateStr);
                    timeSynced = true;
                    LOG_INFO_MODULE("WEATHER", "时间同步成功: %s %s", dateStr.c_str(), timeStr.c_str());
                }
                
                // 每秒更新时间
                static String lastTimeStr = "";
                if (timeStr != lastTimeStr) {
                    IPS.updateTime(timeStr);
                    lastTimeStr = timeStr;
                }
            }
            
            // 天气更新功能已禁用
            // LOG_INFO_MODULE("WEATHER", "天气更新功能已禁用");
        }
    }
    
    /* ===================== 温湿度传感器循环 ===================== */
    // 更新传感器数据
    environmentDHT11.loop();  // 环境温湿度传感器
    stoveDHT11.loop();        // 炉子温湿度传感器
    
    /* ===================== 屏幕实时数据更新 ===================== */
static int lastEnvironmentTemp = -999;
static float lastEnvironmentHumidity = -999.0f;
static int lastStoveTemp = -999;
static bool lastPowerState = false;
static SmartTemperatureMode lastMode = SMART_MODE_AUTO;
static int lastTargetTemp = -999;

// 更新环境温度和湿度（局部刷新，只有变化时才更新）
if (environmentDHT11.isValid()) {
    int currentTemp = (int)environmentDHT11.getTemperature();
    float currentHumidity = environmentDHT11.getHumidity();
    
    if (currentTemp != lastEnvironmentTemp) {
        IPS.updateTemperature(currentTemp);
        lastEnvironmentTemp = currentTemp;
    }
    
    if (abs(currentHumidity - lastEnvironmentHumidity) > 0.5f) {
        IPS.updateHumidity((int)currentHumidity);
        lastEnvironmentHumidity = currentHumidity;
    }
}

// 更新炉子温度（局部刷新，只有变化时才更新）
if (stoveDHT11.isValid()) {
    int currentStoveTemp = (int)stoveDHT11.getTemperature();
    int currentTargetTemp = smartTempController.getTargetTemperature();
    
    if (currentStoveTemp != lastStoveTemp || currentTargetTemp != lastTargetTemp) {
        IPS.updateSTOVEtemperature(currentStoveTemp, currentTargetTemp);
        lastStoveTemp = currentStoveTemp;
        lastTargetTemp = currentTargetTemp;
    }
}

// 更新炉子状态和模式（局部刷新，只有变化时才更新）
bool currentPowerState = smartTempController.isPowerOn();
SmartTemperatureMode currentMode = smartTempController.getCurrentMode();

if (currentPowerState != lastPowerState) {
    IPS.updateSTOVEStatus(currentPowerState);
    lastPowerState = currentPowerState;
}

if (currentMode != lastMode) {
    IPS.updateSTOVEMode((int)currentMode);
    lastMode = currentMode;
}
    
    /* ===================== 执行器循环 ===================== */
    buzzer.loop();
    
    /* ===================== 智能温度控制器循环 ===================== */
    smartTempController.loop();
    
    /* ===================== AP控制模式循环 ===================== */
    apControl.loop();
    
    /* ===================== 延迟循环 ===================== */
    // 独立模式下的基础循环，无复杂控制逻辑
}

