#include <Arduino.h>
#include "Network/WeatherTimeService.h"
#include "Log/LogUtil.h"

// 构造函数：初始化配置和 NTP 客户端
WeatherTimeService::WeatherTimeService(const char* ssid, const char* password,
                                       const char* weatherHost, const char* weatherApiKey,
                                       const char* city)
    : _ssid(ssid),
      _password(password),
      _weatherHost(weatherHost),
      _weatherApiKey(weatherApiKey),
      _city(city),
      _timeClient(_ntpUDP, "ntp.tencent.com", 8 * 3600, 60000),
      _wifiConnecting(false),
      _wifiInitialized(false),
      _wifiConnectStart(0),
      _lastReconnectAttempt(0),
      // 新增变量初始化
      _baseEpochTime(0),
      _lastSyncMillis(0),
      _isTimeAutoIncrementReady(false),
      // 原时间/天气标记初始化（补充完整）
      _timeFirstSuccess(false),
      _weatherFirstSuccess(false),
      _lastTimeUpdate(0),
      _lastWeatherUpdate(0) {
  _currentWeather.isValid = false;
}

// 初始化服务：启动 NTP + 重置 WiFi 状态
void WeatherTimeService::begin() {
  Serial.begin(115200);
  LOG_INFO("天气时间服务初始化中...");

  // 初始化 NTP 客户端
  _timeClient.begin();

  // 重置 WiFi 状态标记
  _wifiConnecting = false;
  _wifiInitialized = false;
  _wifiConnectStart = 0;
  _lastReconnectAttempt = 0;
}

// ===================== WiFi 连接管理 =====================
bool WeatherTimeService::isWiFiConnected() {
  return WiFi.status() == WL_CONNECTED;
}

// 处理 WiFi 连接（非阻塞，优先复用已有连接）
void WeatherTimeService::handleWiFiConnection() {
  // 1. 优先检查：是否已有有效 WiFi 连接？
  if (isWiFiConnected()) {
    if (!_wifiInitialized) {
      LOG_INFO("检测到已存在 WiFi 连接，直接复用");
      _wifiInitialized = true;
      // 连接成功后，立即尝试更新数据
      updateTime();
      printTimeInfo();
      updateWeather();
      printWeatherInfo();
    }
    return;  // 已有连接，直接返回
  }

  // 2. 无有效连接：执行重连逻辑（非阻塞）
  if (!_wifiConnecting) {
    LOG_INFO("WiFi 未连接，开始连接...");
    WiFi.begin(_ssid, _password);
    _wifiConnecting = true;
    _wifiConnectStart = millis();
  } else {
    // 3. 正在连接中：检查超时（10 秒超时）
    if (millis() - _wifiConnectStart > 10000) {
      _wifiConnecting = false;
      LOG_INFO("WiFi 连接超时，将重试");
      _lastReconnectAttempt = millis();
    }
    // 非阻塞，无需额外操作
  }

  // 4. 连接失败后：间隔 5 秒重试（防频繁重试）
  if (!isWiFiConnected() && millis() - _lastReconnectAttempt > 5000) {
    LOG_INFO("尝试重连 WiFi...");
    WiFi.begin(_ssid, _password);
    _wifiConnecting = true;
    _wifiConnectStart = millis();
    _lastReconnectAttempt = millis();
  }
}

// 主动触发重连（外部调用）
bool WeatherTimeService::reconnectWiFi() {
  if (!_wifiConnecting) {
    LOG_INFO("手动触发 WiFi 重连...");
    WiFi.begin(_ssid, _password);
    _wifiConnecting = true;
    _wifiConnectStart = millis();
    return true;
  }
  LOG_INFO("WiFi 正在重连中，无需重复触发");
  return false;
}

// ===================== 时间更新逻辑 =====================
void WeatherTimeService::calculateDateTime(unsigned long epochTime) {
  const unsigned long SECONDS_PER_DAY = 86400UL;
  const unsigned long SECONDS_PER_HOUR = 3600UL;
  const unsigned long SECONDS_PER_MINUTE = 60UL;

  // 计算时分秒
  unsigned long remainingSeconds = epochTime % SECONDS_PER_DAY;
  _currentTime.hour = remainingSeconds / SECONDS_PER_HOUR;
  remainingSeconds %= SECONDS_PER_HOUR;
  _currentTime.minute = remainingSeconds / SECONDS_PER_MINUTE;
  _currentTime.second = remainingSeconds % SECONDS_PER_MINUTE;

  // 计算年月日（从 1970 年开始）
  unsigned long totalDays = epochTime / SECONDS_PER_DAY;
  _currentTime.year = 1970;

  while (true) {
    bool isLeapYear = (_currentTime.year % 4 == 0 && _currentTime.year % 100 != 0) ||
                      (_currentTime.year % 400 == 0);
    unsigned int daysInYear = isLeapYear ? 366 : 365;

    if (totalDays < daysInYear) break;
    totalDays -= daysInYear;
    _currentTime.year++;
  }

  // 计算月份
  const unsigned int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  _currentTime.month = 0;
  while (_currentTime.month < 12) {
    unsigned int days = daysInMonth[_currentTime.month];
    // 处理闰年 2 月
    if (_currentTime.month == 1 &&
        ((_currentTime.year % 4 == 0 && _currentTime.year % 100 != 0) ||
         (_currentTime.year % 400 == 0))) {
      days = 29;
    }

    if (totalDays < days) break;
    totalDays -= days;
    _currentTime.month++;
  }

  // 转换为 1-12 月和 1-31 日
  _currentTime.month++;
  _currentTime.day = totalDays + 1;

  // 格式化字符串
  _currentTime.date = String(_currentTime.year) + "/" +
                      formatNumber(_currentTime.month) + "/" +
                      formatNumber(_currentTime.day);
  _currentTime.time = formatNumber(_currentTime.hour) + ":" +
                      formatNumber(_currentTime.minute) + ":" +
                      formatNumber(_currentTime.second);
}

String WeatherTimeService::formatNumber(int num) {
  return (num < 10) ? "0" + String(num) : String(num);
}

bool WeatherTimeService::updateTime() {
  if (_timeClient.update()) {
    unsigned long epochTime = _timeClient.getEpochTime();
    calculateDateTime(epochTime);  // 更新内部时间结构体

    // 新增：记录基准时间和同步时的系统时间（用于后续递增计算）
    _baseEpochTime = epochTime;       // 保存当前同步的epoch秒数
    _lastSyncMillis = millis();       // 保存当前系统时间（毫秒）
    _isTimeAutoIncrementReady = true; // 标记可开始自动递增

    LOG_DEBUG("时间更新: %s %s", _currentTime.date.c_str(), _currentTime.time.c_str());
    return true;
  } else {
    LOG_INFO("NTP 时间更新失败");
    return false;
  }
}

TimeInfo WeatherTimeService::getTimeInfo() {
  // 如果未同步成功，直接返回最后一次记录的时间
  if (!_isTimeAutoIncrementReady) {
    return _currentTime;
  }

  // 计算从上次同步到现在的毫秒数偏移
  unsigned long currentMillis = millis();
  unsigned long elapsedMillis = currentMillis - _lastSyncMillis;

  // 处理millis()溢出（如果当前时间小于上次同步时间，说明溢出）
  if (currentMillis < _lastSyncMillis) {
    elapsedMillis = (ULONG_MAX - _lastSyncMillis) + currentMillis;
  }

  // 转换为秒数偏移（只保留整数秒）
  unsigned long elapsedSeconds = elapsedMillis / 1000;

  // 计算当前总epoch秒数（基准时间 + 偏移秒数）
  unsigned long currentEpoch = _baseEpochTime + elapsedSeconds;

  // 根据当前epoch秒数更新时间结构体（复用现有计算逻辑）
  calculateDateTime(currentEpoch);

  // 返回更新后的时间
  return _currentTime;
}

void WeatherTimeService::printTimeInfo() {
  LOG_INFO("\n===== 时间信息 =====");
  LOG_INFO("日期: %s", _currentTime.date.c_str());
  LOG_INFO("时间: %s", _currentTime.time.c_str());
  LOG_INFO("====================");
}

// ===================== 天气更新逻辑 =====================
bool WeatherTimeService::updateWeather() {
  WiFiClient client;
  const int httpPort = 80;

  // 连接天气服务器
  if (!client.connect(_weatherHost, httpPort)) {
    LOG_INFO("连接天气服务器失败");
    return false;
  }

  // 构建 API 请求（以心知天气为例，需根据实际 API 调整）
  String url = "/v3/weather/now.json?key=";
  url += _weatherApiKey;
  url += "&location=";
  url += _city;
  url += "&language=zh-Hans&unit=c";

  client.print(String("GET ") + url + " HTTP/1.1\r\n" +
               "Host: " + _weatherHost + "\r\n" +
               "Connection: close\r\n\r\n");

  // 非阻塞等待响应（超时 5 秒）
  unsigned long timeout = millis();
  while (client.available() == 0) {
    if (millis() - timeout > 5000) {
      client.stop();
      LOG_INFO("天气请求超时");
      return false;
    }
    yield();  // 让出 CPU，避免阻塞
  }

  // 读取响应（非阻塞）
  String response = "";
  while (client.available()) {
    response += client.readStringUntil('\n');
    yield();
  }
  client.stop();

  // 提取 JSON 部分
  int jsonStart = response.indexOf('{');
  if (jsonStart == -1) {
    LOG_INFO("未找到 JSON 数据");
    return false;
  }
  String jsonResponse = response.substring(jsonStart);
  jsonResponse.trim();

  LOG_DEBUG("天气 JSON: %s", jsonResponse.c_str());

  // 解析 JSON
  const size_t capacity = 512;
  DynamicJsonDocument doc(capacity);
  DeserializationError error = deserializeJson(doc, jsonResponse);

  if (error) {
    LOG_INFO("JSON 解析失败: %s", error.c_str());
    return false;
  }

  // 验证数据结构
  if (!doc.containsKey("results") || doc["results"].size() == 0) {
    LOG_INFO("天气数据结构错误");
    return false;
  }

  // 提取数据
  JsonObject results = doc["results"][0];

  // 城市信息
  _currentWeather.cityName = results["location"]["name"].as<String>();

  // 天气和温度
  JsonObject now = results["now"];
  _currentWeather.weather = now["text"].as<String>();
  _currentWeather.temperature = now["temperature"].as<String>();

  // 更新时间
  _currentWeather.updateTime = results["last_update"].as<String>();
  _currentWeather.updateTime.replace("T", " ");
  _currentWeather.updateTime = _currentWeather.updateTime.substring(0, 16);

  _currentWeather.isValid = true;
  return true;
}

WeatherData WeatherTimeService::getWeatherInfo() {
  return _currentWeather;
}

void WeatherTimeService::printWeatherInfo() {
  if (!_currentWeather.isValid) {
    LOG_INFO("无有效天气数据");
    return;
  }

  LOG_INFO("\n===== 天气信息 =====");
  LOG_INFO("城市: %s", _currentWeather.cityName.c_str());
  LOG_INFO("天气: %s", _currentWeather.weather.c_str());
  LOG_INFO("温度: %s°C", _currentWeather.temperature.c_str());
  LOG_INFO("更新时间: %s", _currentWeather.updateTime.c_str());
  LOG_INFO("====================");
}


void WeatherTimeService::WeatherTimeServiceLoop() {
  // 处理WiFi连接（非阻塞）
  if (isWiFiConnected()) {
    if (!_wifiInitialized) {
      LOG_INFO("WiFi已连接，开始初始化数据...");
      _wifiInitialized = true;
    }

    // 动态更新时间（核心逻辑：仅定时同步基准时间，递增由内部自动处理）
    unsigned long currentMillis = millis();
    unsigned long timeInterval = _timeFirstSuccess ? _TIME_LONG_INTERVAL : _SHORT_INTERVAL;
    if (currentMillis - _lastTimeUpdate >= timeInterval || currentMillis < _lastTimeUpdate) {
      if (updateTime()) {
        _timeFirstSuccess = true;  // 首次成功后切换为长间隔
        LOG_INFO("时间同步成功，下次同步间隔为%d分钟", _TIME_LONG_INTERVAL/60000);
      }
      _lastTimeUpdate = currentMillis;
    }

    // 天气更新逻辑保持不变
    unsigned long weatherInterval = _weatherFirstSuccess ? _WEATHER_LONG_INTERVAL : _SHORT_INTERVAL;
    if (currentMillis - _lastWeatherUpdate >= weatherInterval || currentMillis < _lastWeatherUpdate) {
      if (updateWeather()) {
        _weatherFirstSuccess = true;
        LOG_INFO("天气更新成功，下次更新间隔为%d小时", _WEATHER_LONG_INTERVAL/3600000);
      }
      _lastWeatherUpdate = currentMillis;
    }
  } else {
    // // WiFi未连接时的处理（保持不变）
    // if (!_wifiConnecting && millis() - _lastReconnectAttempt > 5000) {
    //   LOG_INFO("WiFi未连接，尝试重连...");
    //   WiFi.begin(_ssid, _password);
    //   _wifiConnecting = true;
    //   _wifiConnectStart = millis();
    //   _lastReconnectAttempt = millis();
    // } else if (_wifiConnecting && millis() - _wifiConnectStart > 10000) {
    //   _wifiConnecting = false;
    //   LOG_WARN("WiFi连接超时，5秒后重试");
    // }
  }
}

//获取时间是否同步
bool WeatherTimeService::isTimeSynced() {
  return _timeFirstSuccess;
}
//获取天气是否同步
bool WeatherTimeService::isWeatherSynced() {
  return _weatherFirstSuccess;
}

//获取时间字符串
String WeatherTimeService::getTimeStr() {
  return _currentTime.time;
}
//获取日期字符串
String WeatherTimeService::getDateStr() {
  return _currentTime.date;
}
