#ifndef WEATHER_TIME_SERVICE_H
#define WEATHER_TIME_SERVICE_H

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <ArduinoJson.h>

// 天气数据结构体
struct WeatherData {
    String cityName;
    String weather;
    String temperature;
    String updateTime;
    bool isValid;
};

// 时间信息结构体
struct TimeInfo {
    int year;
    int month;
    int day;
    int hour;
    int minute;
    int second;
    String date;  // 格式: yyyy/mm/dd
    String time;  // 格式: hh:mm:ss
};

class WeatherTimeService {
private:
    // WiFi 配置（从构造函数传入）
    const char* _ssid;
    const char* _password;

    // 天气 API 配置
    const char* _weatherHost;
    const char* _weatherApiKey;
    const char* _city;

    // 数据存储
    TimeInfo _currentTime;
    WeatherData _currentWeather;

    // NTP 客户端
    WiFiUDP _ntpUDP;
    NTPClient _timeClient;

    // WiFi 状态标记
    bool _wifiConnecting;   // 是否正在执行连接操作
    bool _wifiInitialized;  // 是否已通过本服务完成初始化
    unsigned long _wifiConnectStart;  // 连接开始时间（用于超时判断）
    unsigned long _lastReconnectAttempt;  // 上次重试时间（防频繁重试）

    // 动态更新间隔相关（核心新增）
    bool _timeFirstSuccess;  // 时间首次获取成功标记
    bool _weatherFirstSuccess;  // 天气首次获取成功标记
    unsigned long _lastTimeUpdate;  // 上次时间更新时间
    unsigned long _lastWeatherUpdate;  // 上次天气更新时间

    // 新增：时间自动递增相关变量
    unsigned long _baseEpochTime;      // 基准时间（最后一次同步的epoch秒数）
    unsigned long _lastSyncMillis;     // 最后一次同步的系统时间（毫秒）
    bool _isTimeAutoIncrementReady;    // 标记是否已准备好自动递增（首次同步后为true）

    // 间隔常量（新增：短间隔用于重试，长间隔用于正常更新）
    const unsigned long oneSecond = 1000; // 1秒
    const unsigned long _SHORT_INTERVAL = 3000;  // 3秒（重试间隔）
    const unsigned long _TIME_LONG_INTERVAL = 600000;  // 10分钟（10*60*1000）
    const unsigned long _WEATHER_LONG_INTERVAL = 7200000;  // 2小时（2*60*60*1000）

    // 辅助函数
    void calculateDateTime(unsigned long epochTime);
    String formatNumber(int num);


public:
    // 构造函数：初始化配置
    WeatherTimeService(const char* ssid, const char* password,
                       const char* weatherHost, const char* weatherApiKey,
                       const char* city);

    // 初始化服务（NTP + WiFi 状态重置）
    void begin();

    // 核心循环方法（新增：自动处理连接和更新）
    void WeatherTimeServiceLoop();

    // WiFi 连接管理（非阻塞）
    void handleWiFiConnection();
    bool reconnectWiFi();  // 主动触发重连
    bool isWiFiConnected();  // 封装 WiFi 连接判断

    // 时间更新
    bool updateTime();
    TimeInfo getTimeInfo();
    void printTimeInfo();

    // 天气更新
    bool updateWeather();
    WeatherData getWeatherInfo();
    void printWeatherInfo();

    //获取时间是否同步
    bool isTimeSynced();
    //获取天气是否同步
    bool isWeatherSynced();

    //获取时间字符串
    String getTimeStr();
    //获取日期字符串
    String getDateStr();


};

#endif  // WEATHER_TIME_SERVICE_H