#ifndef WIFI_PROVISION_H
#define WIFI_PROVISION_H

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <WiFiManager.h>
#include <LittleFS.h>
#include "Log/LogUtil.h"

// 常量定义（与无错案例保持一致）
#define AP_SSID_PREFIX    "ESP8266-"  // 配网热点前缀
#define AP_DEFAULT_PASS   "12345678"  // 配网热点密码
#define CONFIG_TIMEOUT_MS 120000      // 配网超时时间(ms)
#define BIND_CODE_FILE    "/bind_code.txt"  // 绑定码存储路径
#define BIND_CODE_MAX_LEN 32          // 绑定码最大长度（与无错案例一致）

class WiFiProvision {
private:
    // 单例模式（简化实现，避免复杂逻辑）
    static WiFiProvision *instance;
    ::WiFiManager wifiManager;
    // 自定义绑定码参数（与无错案例一致：提前初始化，不动态赋值）
    WiFiManagerParameter customBindCode;

    // 状态标记（仅保留必要项，避免冗余）
    bool isProvisioning = false; // 是否正在配网（用户主动触发）
    unsigned long provisionStartMs = 0; // 配网开始时间
    bool hasSavedWiFi = false; // 是否有已保存的WiFi
    bool hasSavedBindCode = false; // 是否已保存绑定码
    String deviceBindCode = ""; // 存储的绑定码

    // 私有构造函数（仅初始化一次参数，与无错案例一致）
    WiFiProvision() : customBindCode("bind_code", "设备绑定码", "", BIND_CODE_MAX_LEN) {
    };

    // 工具函数（简化实现，避免旧版本接口冲突）
    bool initFileSystem(); // 初始化文件系统
    void loadSavedConfig(); // 加载已保存的WiFi+绑定码
    void saveBindCode(const String &code); // 保存绑定码到文件

public:
    // 单例禁止拷贝（保留基础安全特性）
    WiFiProvision(const WiFiProvision &) = delete;

    WiFiProvision &operator=(const WiFiProvision &) = delete;

    // 单例接口（简化实现）
    static WiFiProvision *getInstance();

    // 核心接口（与无错案例逻辑对齐）
    void begin(); // 初始化（仅检测配置，不主动配网）
    void loop(); // 主循环（检测WiFi/配网状态）
    void startProvisionMode(); // 启动配网（用户主动触发，无多余参数）
    void stopProvisionMode(); // 停止配网
    void factoryReset(); // 恢复出厂设置（清除所有配置）

    // 状态查询接口（供其他模块调用）
    bool isWiFiConnected(); // WiFi是否已连接
    bool isProvisioningMode(); // 是否正在配网
    String getBindCode(); // 获取绑定码
};

#endif
