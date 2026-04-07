#ifndef AP_CONTROL_H
#define AP_CONTROL_H

#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <FS.h>
#include <LittleFS.h>

// 预定义宏
#define AP_SSID "STOVE_AP_192.168.4.1"
#define AP_PASSWORD ""  // 开放WiFi，无密码
#define AP_CHANNEL 1
#define AP_MAX_CONNECTIONS 4
#define AP_IP "192.168.4.1"
#define AP_GATEWAY "192.168.4.1"
#define AP_SUBNET "255.255.255.0"

// 预设方案结构
struct PresetScheme {
    char name[20];
    uint8_t temp;
    uint8_t fanSpeed;
    uint8_t mode;
    bool isAutoMode;
    uint8_t timerHour;
    uint8_t timerMinute;
    bool isActive;
};

// 定时任务结构
struct TimerTask {
    uint8_t id;
    uint8_t hour;
    uint8_t minute;
    uint8_t action;
    uint8_t value;
    bool isActive;
    uint8_t repeatDays; // 位掩码：0=周日,1=周一,...,6=周六
};

// 设备配置结构
struct DeviceConfig {
    char deviceName[32];
    uint8_t defaultTemp;
    uint8_t defaultFanSpeed;
    uint8_t safetyThreshold;
    uint8_t ecoModeTemp;
    uint8_t nightModeStart;
    uint8_t nightModeEnd;
    bool autoSaveConfig;
    bool enableOTA;
    uint8_t displayBrightness;
};

// 统计数据结构
struct UsageStats {
    uint32_t totalRuntime;      // 总运行时长(分钟)
    uint32_t todayRuntime;      // 今日运行时长
    float totalPowerConsumption; // 总功耗(kWh)
    uint32_t heatingCycles;     // 加热循环次数
    uint32_t alarmCount;        // 报警次数
    float avgTemp;              // 平均温度
    uint32_t personDetections;  // 人员检测次数
};

class APControl {
private:
    WebServer server;
    bool isAPActive;
    char ssid[32];
    char password[32];
    unsigned long lastConnectionTime;
    const unsigned long AP_TIMEOUT = 120000; // 2分钟超时
    
    // 配置数据
    DeviceConfig config;
    PresetScheme presets[8];
    TimerTask timers[16];
    UsageStats stats;
    
    // Web页面处理函数
    void handleRoot();
    void handleAPI();
    void handleConfig();
    void handlePresets();
    void handleTimers();
    void handleStats();
    void handleUpdate();
    void handleFileUpload();
    
    // API处理函数
    void handleGetStatus();
    void handleSetControl();
    void handleGetConfig();
    void handleSetConfig();
    void handleGetPresets();
    void handleSetPresets();
    void handleGetTimers();
    void handleSetTimers();
    void handleGetStats();
    void handleResetStats();
    
    // 辅助函数
    String createJSONResponse(bool success, const String& message, JsonDocument* doc = nullptr);
    void saveConfigToFS();
    void loadConfigFromFS();
    void resetToDefaults();
    String generateHTMLPage(const String& title, const String& content);
    String getContentType(const String& filename);
    
public:
    APControl();
    ~APControl();
    
    // 初始化和配置
    bool begin(const char* customSSID = nullptr, const char* customPassword = nullptr);
    void end();
    bool isActive() const { return isAPActive; }
    
    // 网络管理
    void startAP();
    void stopAP();
    void restartAP();
    String getSSID() const { return String(ssid); }
    String getPassword() const { return String(password); }
    String getIP() const { return String(AP_IP); }
    
    // 配置管理
    void setDeviceName(const char* name);
    String getDeviceName() const { return String(config.deviceName); }
    void setDefaultTemp(uint8_t temp);
    void setDefaultFanSpeed(uint8_t speed);
    void setSafetyThreshold(uint8_t threshold);
    void setEcoModeTemp(uint8_t temp);
    void setNightMode(uint8_t start, uint8_t end);
    void setDisplayBrightness(uint8_t brightness);
    
    // 预设管理
    uint8_t getPresetCount() const { return 8; }
    PresetScheme* getPresets() { return presets; }
    bool setPreset(uint8_t index, const PresetScheme& preset);
    bool activatePreset(uint8_t index);
    
    // 定时任务管理
    uint8_t getTimerCount() const { return 16; }
    TimerTask* getTimers() { return timers; }
    bool setTimer(uint8_t index, const TimerTask& timer);
    bool activateTimer(uint8_t index, bool active);
    void checkTimers();
    
    // 统计数据
    UsageStats* getStats() { return &stats; }
    void updateStats(bool isHeating, float temp, bool personDetected);
    void resetStats();
    
    // 主循环调用
    void loop();
    
    // 回调函数（由主程序设置）
    std::function<void(uint8_t temp, uint8_t fanSpeed, bool power)> onControlCommand;
    std::function<void(const PresetScheme& preset)> onPresetActivate;
    std::function<void(const TimerTask& timer)> onTimerExecute;
    std::function<String()> onGetStatus;
    std::function<bool(const String& action, JsonDocument& params)> onCustomCommand;
};

// 全局实例声明
extern APControl apControl;

#endif // AP_CONTROL_H
