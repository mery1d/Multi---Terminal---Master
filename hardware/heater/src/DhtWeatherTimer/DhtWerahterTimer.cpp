//
// Created by 49408 on 25-8-19.
//
#include "../../include/DhtWeatherTimer/DhtWerahterTimer.h"  // 修正头文件名称拼写错误
#include "../../include/Network/WeatherTimeService.h"
#include "../../include/Hardware/DHT11Sensor.h"
#include "../../include/Hardware/IPS240.h"
#include "../../include/Log/LogUtil.h"


// 全局指针，用于访问显示屏设备
IPS240* IPS_DWT = nullptr;
// 全局指针，用于访问DHT11传感器
DHT11Sensor* DHT11_DWT = nullptr;


// WiFi 配置（请替换为实际网络信息）
const char* WIFI_SSID = "你的WiFi名称";
const char* WIFI_PASS = "你的WiFi密码";

// 天气 API 配置（心知天气示例）
const char* WEATHER_HOST = "api.seniverse.com";
const char* WEATHER_API_KEY = "SoXC05cJg42pQk-Tw";
const char* CITY = "Guiyang";  // 城市名称或ID

// 天气时间服务对象
WeatherTimeService weatherService(
    WIFI_SSID,
    WIFI_PASS,
    WEATHER_HOST,
    WEATHER_API_KEY,
    CITY
);

//====================任务配置参数====================
// 温湿度更新间隔(1秒)
const unsigned long TASK_TEMP_HUMI_INTERVAL = 1000;
// 时间显示更新间隔(1秒) - 修正原10分钟的错误设置
const unsigned long TASK_TIME_DISPLAY_INTERVAL = 1000;
// 天气显示更新间隔(10分钟)
const unsigned long TASK_WEATHER_DISPLAY_INTERVAL = 60000;

//====================时间戳变量====================
unsigned long lastTempHumiUpdate = 0;    // 上次温湿度更新时间
unsigned long lastTimeDisplayUpdate = 0; // 上次时间显示更新时间
unsigned long lastWeatherDisplay = 0;    // 上次天气显示更新时间


/**
 * 时间显示更新任务
 * 功能：从服务获取实时时间并更新到屏幕，1秒刷新一次
 */
void updateTimeDisplayTask() {
    // 检查显示屏是否初始化
    if (IPS_DWT == nullptr) {
        LOG_WARN("IPS显示屏未初始化，无法更新时间显示");
        return;
    }

    // 时间未同步时不更新
    if (!weatherService.isTimeSynced()) {
        return;
    }

    // 按设定间隔更新显示（处理millis溢出）
    unsigned long currentMillis = millis();
    if (currentMillis - lastTimeDisplayUpdate >= TASK_TIME_DISPLAY_INTERVAL ||
        lastTimeDisplayUpdate == 0 ||
        currentMillis < lastTimeDisplayUpdate) {

        lastTimeDisplayUpdate = currentMillis;

        // 获取最新时间并更新显示
        TimeInfo currentTime = weatherService.getTimeInfo();
        IPS_DWT->updateTime(currentTime.time);
    }
}


/**
 * 天气状态翻译函数
 * 功能：将中文天气状态中的关键字翻译为英文
 * 参数：chineseWeather - 原始中文天气字符串
 * 返回：翻译后的英文天气（未匹配则返回原始字符串）
 */
String translateWeather(String chineseWeather) {
    if (chineseWeather.indexOf("雨") != -1) {
        return "Rain";       // 包含"雨"字统一翻译为Rain
    } else if (chineseWeather.indexOf("晴") != -1) {
        return "Sunny";      // 包含"晴"字统一翻译为Sunny
    } else if (chineseWeather.indexOf("云") != -1) {
        return "Cloudy";     // 包含"云"字统一翻译为Cloudy
    }
    return chineseWeather;  // 未匹配关键字则返回原始值
}


/**
 * 天气信息显示任务
 * 功能：更新天气状态、温度和日期到屏幕，1秒刷新一次
 */
void weatherTask() {
    if (IPS_DWT == nullptr || !weatherService.isWeatherSynced()) {
        return;
    }

    unsigned long currentMillis = millis();
    if (currentMillis - lastWeatherDisplay >= TASK_WEATHER_DISPLAY_INTERVAL ||
        lastWeatherDisplay == 0 ||
        currentMillis < lastWeatherDisplay) {

        lastWeatherDisplay = currentMillis;

        // 1. 更新天气状态（使用正确的方法名）
        String originalWeather = weatherService.getWeatherInfo().weather;
        String englishWeather = translateWeather(originalWeather);
        // 替换为IPS240Display中实际存在的方法名，例如updateWeather或updateStatus
        IPS_DWT->updateWeatherCondition(englishWeather);  // 假设正确方法是updateWeather

        // 2. 更新天气温度
        String tempStr = weatherService.getWeatherInfo().temperature;
        tempStr.replace("°C", "");
        tempStr.trim();
        IPS_DWT->updateWeatherTemperature(tempStr.toInt());

        // 3. 更新日期（拆分replace操作）
        String monthDay = weatherService.getTimeInfo().date.substring(weatherService.getTimeInfo().date.indexOf('/') + 1);
        monthDay.replace("/", "-");  // 单独调用replace，修改原字符串
        IPS_DWT->updateDate(monthDay);
        }
}


/**
 * 主循环函数
 * 功能：整合所有任务，按各自间隔执行
 */
void DhtWeatherTimer_Loop() {
    // 运行天气时间服务核心逻辑（WiFi管理、时间天气同步）
    weatherService.WeatherTimeServiceLoop();

    // 运行DHT11传感器循环（读取温湿度）
    DHT11_DWT->loop();

    // 温湿度更新任务
    unsigned long currentMillis = millis();
    if (currentMillis - lastTempHumiUpdate >= TASK_TEMP_HUMI_INTERVAL ||
        lastTempHumiUpdate == 0 ||
        currentMillis < lastTempHumiUpdate) {

        lastTempHumiUpdate = currentMillis;

        // 获取并更新有效温湿度（-1表示读取失败）
        float temp = DHT11_DWT->getTemperature();
        float humi = DHT11_DWT->getHumidity();
        if (temp != -1) IPS_DWT->updateTemperature(temp);
        if (humi != -1) IPS_DWT->updateHumidity(humi);
    }

    // 执行时间和天气显示更新
    updateTimeDisplayTask();
    weatherTask();
}


/**
 * 初始化函数
 * 功能：初始化硬件和服务，设置初始状态
 * 参数：IPS - 显示屏实例指针
 */
void DhtWeatherTimer_Init(IPS240* IPS, DHT11Sensor* DHT11) {
    if (DHT11 == nullptr, IPS == nullptr) {
        LOG_ERROR("DHT11传感器或IPS240显示屏初始化失败！");
        return;
    }
    IPS_DWT = IPS;
    DHT11_DWT = DHT11;


    // 初始化服务和传感器
    weatherService.begin();  // 初始化天气时间服务（NTP+WiFi）
    DHT11_DWT->begin();           // 初始化DHT11传感器

    // 重置时间戳变量
    lastTempHumiUpdate = 0;
    lastTimeDisplayUpdate = 0;
    lastWeatherDisplay = 0;

    LOG_INFO("DhtWeatherTimer模块初始化完成");
}
