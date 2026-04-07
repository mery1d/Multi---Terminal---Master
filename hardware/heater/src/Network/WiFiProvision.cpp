#include "../../include/Network/WiFiProvision.h"

#include "../../include/Network/DeviceSN.h"
#include "../../include/Network/Mqtt.h"

// 单例实例初始化（简化，与无错案例逻辑一致）
WiFiProvision *WiFiProvision::instance = nullptr;

// 单例获取（简化，避免复杂判断）
WiFiProvision *WiFiProvision::getInstance() {
    if (instance == nullptr) {
        instance = new WiFiProvision();
    }
    return instance;
}

// 初始化文件系统（保留基础功能，不增加复杂逻辑）
bool WiFiProvision::initFileSystem() {
    if (!LittleFS.begin()) {
        LOG_ERROR("文件系统初始化失败，无法读取保存的配置");
        return false;
    }
    LOG_INFO("文件系统初始化成功");
    return true;
}

// 加载已保存的配置（简化：仅读取，不动态修改参数）
void WiFiProvision::loadSavedConfig() {
    // 1. 检测已保存的WiFi（使用WiFiManager自带接口，避免冲突）
    hasSavedWiFi = wifiManager.getWiFiIsSaved();
    if (hasSavedWiFi) {
        LOG_INFO("检测到已保存的WiFi配置，上电后将自动连接");
    } else {
        LOG_INFO("未检测到已保存的WiFi，仅执行离线任务，需用户主动配网");
    }

    // 2. 检测已保存的绑定码（仅读取，不修改customBindCode默认值）
    if (LittleFS.exists(BIND_CODE_FILE)) {
        File file = LittleFS.open(BIND_CODE_FILE, "r");
        if (file) {
            deviceBindCode = file.readStringUntil('\n');
            deviceBindCode.trim();
            file.close();
            hasSavedBindCode = true;
            LOG_INFO("检测到已保存的绑定码: %s", deviceBindCode.c_str());
        }
    } else {
        hasSavedBindCode = false;
        deviceBindCode = "";
        LOG_INFO("未检测到已保存的绑定码（首次配网需输入）");
    }
}

// 保存绑定码（简化实现，确保文件写入正确）
void WiFiProvision::saveBindCode(const String &code) {
    deviceBindCode = code;
    File file = LittleFS.open(BIND_CODE_FILE, "w");
    if (file) {
        file.println(deviceBindCode);
        file.close();
        hasSavedBindCode = true;
        LOG_INFO("绑定码已保存: %s", deviceBindCode.c_str());
        // MqttLight_StartDeviceBind(deviceBindCode.c_str()); // 暂时注释掉，MQTT功能未实现
    } else {
        LOG_ERROR("绑定码保存失败");
    }
}

// 初始化（彻底简化，与无错案例逻辑对齐：不主动配网）
void WiFiProvision::begin() {
    // 2. 初始化文件系统并加载配置
    initFileSystem();
    loadSavedConfig();

    // 3. 仅自动连接已保存的WiFi（不主动启动配网）
    if (hasSavedWiFi) {
        LOG_INFO("尝试自动连接已保存的WiFi...");
        WiFi.begin(); // 仅启动连接，不阻塞
    } else {
        LOG_INFO("无已保存WiFi，等待用户主动长按配网");
    }
}

// 主循环（彻底简化，仅处理配网状态，与无错案例逻辑一致）
void WiFiProvision::loop() {
    // 1. 处理用户主动触发的配网
    if (isProvisioning) {
        // 配网超时
        if (millis() - provisionStartMs > CONFIG_TIMEOUT_MS) {
            isProvisioning = false;
            WiFi.disconnect();
            wifiManager.stopConfigPortal();
            LOG_ERROR("配网超时（%ds），恢复离线任务", CONFIG_TIMEOUT_MS / 1000);
            return;
        }

        // 配网成功（与无错案例一致：获取绑定码并保存）
        if (WiFi.status() == WL_CONNECTED) {
            isProvisioning = false;
            hasSavedWiFi = true;
            LOG_INFO("配网成功，IP: %s", WiFi.localIP().toString().c_str());

            // 获取绑定码（与无错案例完全一致的取值方式）
            const char *newBindCode = customBindCode.getValue();
            if (strlen(newBindCode) > 0) {
                saveBindCode(newBindCode);
            } else {
                LOG_WARN("绑定码为空，未保存");
            }

            wifiManager.stopConfigPortal();
            LOG_INFO("当前绑定码: %s，恢复所有任务", deviceBindCode.c_str());
        }
    } else {
        // 2. 非配网状态：检测WiFi连接（简化逻辑）
        if (hasSavedWiFi) {
            if (WiFi.status() == WL_CONNECTED) {
                if (!isWiFiConnected()) {
                    LOG_INFO("WiFi重新连接成功，IP: %s", WiFi.localIP().toString().c_str());
                }
            } else {
                if (isWiFiConnected()) {
                    LOG_INFO("WiFi连接断开，继续执行离线任务");
                }
            }
        }
        // 无已保存WiFi：纯离线，不操作
    }
}

// 启动配网（彻底简化，与无错案例逻辑完全对齐）
void WiFiProvision::startProvisionMode() {
    if (isProvisioning) {
        LOG_WARN("已在配网模式中，无需重复启动");
        return;
    }

    // 1. 准备配网环境（与无错案例一致：清除旧配置+断开连接）
    isProvisioning = true;
    provisionStartMs = millis();

    wifiManager.resetSettings(); // 清除旧配置（包括WiFi和参数）
    if (WiFi.status() == WL_CONNECTED) {
        WiFi.disconnect();
        delay(300); // 等待断开完成
    }

    // 2. 添加绑定码参数（与无错案例一致：仅添加一次，不动态修改）
    // 仅在首次配网/无绑定码时添加输入框（核心逻辑保留）
    // if (!MqttLight_GetBoundStatus()) { // 暂时注释掉，MQTT功能未实现
        wifiManager.addParameter(&customBindCode);
        LOG_INFO("配网页面已添加绑定码输入框（没有绑定用户）");
    // } else {
    //     LOG_INFO("配网页面不显示绑定码输入框（已绑定用户）");
    // }

    // 3. 启动配网热点（与无错案例一致：固定热点名+密码）
    String apSsid = AP_SSID_PREFIX + String(ESP.getEfuseMac(), HEX);
    if (!wifiManager.startConfigPortal(apSsid.c_str(), AP_DEFAULT_PASS)) {
        LOG_ERROR("配网热点启动失败，恢复离线任务");
        isProvisioning = false;
    } else {
        LOG_INFO("配网模式启动（用户主动触发）");
        LOG_INFO("热点: %s，密码: %s，访问192.168.4.1配置", apSsid.c_str(), AP_DEFAULT_PASS);
        LOG_INFO("绑定码已获取，当前绑定码: %s", deviceBindCode.c_str());
    }
}

// 停止配网（简化实现）
void WiFiProvision::stopProvisionMode() {
    if (isProvisioning) {
        isProvisioning = false;
        WiFi.disconnect();
        wifiManager.stopConfigPortal();
        LOG_INFO("配网模式已停止，恢复离线任务");
    }
}

// 恢复出厂设置（简化：清除所有配置，回到首次配网状态）
void WiFiProvision::factoryReset() {
    LOG_WARN("=== 执行恢复出厂设置 ===");

    // 1. 清除WiFi配置
    wifiManager.resetSettings();
    hasSavedWiFi = false;
    LOG_INFO("已清除WiFi配置");

    // 2. 清除绑定码（文件+内存）
    deviceBindCode = "";
    hasSavedBindCode = false;
    if (LittleFS.exists(BIND_CODE_FILE)) {
        LittleFS.remove(BIND_CODE_FILE);
        LOG_INFO("已删除绑定码");
    }
    // 3. 清除设备SN
    // DeviceSN::factoryReset(); // 暂时注释掉，DeviceSN功能未实现
    // 4. 清除绑定状态
    // MqttLight_SetBoundStatus(false); // 暂时注释掉，MQTT功能未实现
    // 5. 断开连接并重启
    WiFi.disconnect();
    LOG_WARN("3秒后重启，重启后仅执行离线任务");
    delay(3000);
    ESP.restart();
}

// 查询WiFi连接状态（简化实现）
bool WiFiProvision::isWiFiConnected() {
    return WiFi.status() == WL_CONNECTED;
}

// 查询是否正在配网（简化实现）
bool WiFiProvision::isProvisioningMode() {
    return isProvisioning;
}

// 获取绑定码（供其他模块调用）
String WiFiProvision::getBindCode() {
    return deviceBindCode;
}
