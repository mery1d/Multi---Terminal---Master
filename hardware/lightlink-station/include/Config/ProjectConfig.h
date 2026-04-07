#ifndef PROJECT_CONFIG_H
#define PROJECT_CONFIG_H

// ========================== 跨模块共用的网络配置 ==========================
// WiFi配置（被WiFiManager、Blinker、天气服务等共用）
#define WIFI_SSID_1      ""               // 主WiFi名称
#define WIFI_PASSWORD_1  ""              // 主WiFi密码
#define WIFI_SSID_2      ""           // 备用WiFi（可选）
#define WIFI_PASSWORD_2  ""
#define WIFI_CONNECT_TIMEOUT  15000              // 连接超时（毫秒）
#define WIFI_RECONNECT_INTERVAL  5000            // 重连间隔（毫秒）

// ========================== MQTT服务器配置 ==========================
#define MQTT_SERVER_IP       "101.37.126.152"   // MQTT服务器IP
#define MQTT_SERVER_PORT     1883               // MQTT端口

// 931d0161f5c4
// ========================== 点灯科技配置 ==========================
#define BLINKER_DEVICE_KEY       "931d0161f5c45"  // 设备Key
#define BLINKER_COMM_INTERVAL    200             // 通信间隔（毫秒）

// ========================== 天气/时间服务配置 ======================
#define WEATHER_HOST             "api.seniverse.com"
#define WEATHER_API_KEY          "SoXC05cJg42pQk-Tw"
#define WEATHER_CITY             "liupanshui"
#define NTP_SERVER               "ntp.aliyun.com"  // 时间服务器
#define TIME_ZONE_OFFSET         8                  // 时区（+8）

// ========================== 跨模块时间间隔 =========================
#define TIME_SYNC_INTERVAL        600000   // 时间同步间隔（10分钟）
#define WEATHER_UPDATE_INTERVAL   600000  // 天气更新间隔（10分钟）

// ========================== 日志配置 ===============================
#define LOG_ENABLED               true
#define LOG_DEBUG_ENABLED         true
#define LOG_BAUD_RATE             115200

// 新增配置项
#define DEVICE_NAME "MyDevice"           // 设备名称，用于配网热点
#define AP_CONFIG_PASSWORD "12345678"    // 配网热点密码
#define WIFI_CONNECT_TIMEOUT 15000       // WiFi连接超时时间(ms)
#define WIFI_RECONNECT_INTERVAL 30000    // WiFi重连间隔(ms)
#define CONFIG_MODE_TIMEOUT 300000       // 配网模式超时时间(ms)，5分钟


#endif // PROJECT_CONFIG_H
