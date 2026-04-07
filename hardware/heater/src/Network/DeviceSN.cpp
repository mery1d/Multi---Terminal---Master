#include "../../include/Network/DeviceSN.h"

// 初始化静态成员：内存缓存的SN（初始为空）
String DeviceSN::s_deviceSN = "";

/**
 * 私有方法：生成新的SN（基于ESP32S3的MAC地址）
 */
String DeviceSN::generateSN() {
    // 确保WiFi已启动（无需连接网络，仅需获取MAC地址）
    if (WiFi.getMode() == WIFI_OFF) {
        WiFi.mode(WIFI_STA);
        delay(100); // 等待WiFi模块初始化完成
    }

    // 提取MAC地址并格式化（去除冒号）
    String mac = WiFi.macAddress();
    mac.replace(":", ""); // 示例：EC:FA:BC:D4:FB:B2 → ECFABCD4FBB2

    // 拼接最终SN（前缀+无冒号MAC）
    String newSN = DEVICE_SN_PREFIX + mac;

    // 校验SN合法性（防止异常MAC导致的非法标识）
    if (newSN.length() < strlen(DEVICE_SN_PREFIX) + 12) {
        // 12=MAC地址无冒号长度
        LOG_ERROR("[DeviceSN] 生成的SN非法 | MAC: %s | 非法SN: %s", mac.c_str(), newSN.c_str());
        return "";
    }

    LOG_INFO("[DeviceSN] 生成新SN成功 | SN: %s", newSN.c_str());
    return newSN;
}

/**
 * 私有方法：从LittleFS读取已保存的SN
 */
String DeviceSN::readSNFromStorage() {
    // 检查文件系统是否已初始化（依赖WiFiProvision的文件系统初始化）
    if (!LittleFS.begin() && !LittleFS.exists("/")) {
        LOG_WARN("[DeviceSN] 读取失败：文件系统未初始化");
        return "";
    }

    // 检查SN文件是否存在
    if (!LittleFS.exists(DEVICE_SN_FILE_PATH)) {
        LOG_INFO("[DeviceSN] 读取失败：SN文件不存在 | 路径: %s", DEVICE_SN_FILE_PATH);
        return "";
    }

    // 打开文件并读取内容
    File snFile = LittleFS.open(DEVICE_SN_FILE_PATH, "r");
    if (!snFile) {
        LOG_ERROR("[DeviceSN] 读取失败：无法打开SN文件 | 路径: %s", DEVICE_SN_FILE_PATH);
        return "";
    }

    // 读取SN（去除换行符/空格，避免格式问题）
    String savedSN = snFile.readStringUntil('\n');
    savedSN.trim();
    snFile.close();

    // 校验读取的SN合法性
    if (!savedSN.startsWith(DEVICE_SN_PREFIX)) {
        LOG_ERROR("[DeviceSN] 读取失败：SN格式非法 | 非法SN: %s", savedSN.c_str());
        return "";
    }

    LOG_INFO("[DeviceSN] 从存储读取SN成功 | SN: %s | 路径: %s", savedSN.c_str(), DEVICE_SN_FILE_PATH);
    return savedSN;
}

/**
 * 私有方法：将SN保存到LittleFS
 */
bool DeviceSN::saveSNToStorage(const String &sn) {
    // 校验SN合法性（避免保存非法标识）
    if (!sn.startsWith(DEVICE_SN_PREFIX) || sn.isEmpty()) {
        LOG_ERROR("[DeviceSN] 保存失败：SN格式非法 | 非法SN: %s", sn.c_str());
        return false;
    }

    // 检查文件系统是否已初始化
    if (!LittleFS.begin() && !LittleFS.exists("/")) {
        LOG_ERROR("[DeviceSN] 保存失败：文件系统未初始化");
        return false;
    }

    // 打开文件并写入（覆盖旧文件）
    File snFile = LittleFS.open(DEVICE_SN_FILE_PATH, "w");
    if (!snFile) {
        LOG_ERROR("[DeviceSN] 保存失败：无法创建SN文件 | 路径: %s", DEVICE_SN_FILE_PATH);
        return false;
    }

    // 写入SN并换行（与绑定码等配置文件格式保持一致）
    snFile.println(sn);
    snFile.close();

    LOG_INFO("[DeviceSN] SN保存成功 | SN: %s | 路径: %s", sn.c_str(), DEVICE_SN_FILE_PATH);
    return true;
}

/**
 * 公开方法：初始化设备SN
 */
bool DeviceSN::init() {
    // 1. 优先从内存缓存获取（避免重复初始化）
    if (!s_deviceSN.isEmpty()) {
        LOG_DEBUG("[DeviceSN] 已初始化，直接使用内存缓存的SN | SN: %s", s_deviceSN.c_str());
        return true;
    }

    // 2. 尝试从存储读取已保存的SN
    String savedSN = readSNFromStorage();
    if (!savedSN.isEmpty()) {
        s_deviceSN = savedSN;
        return true;
    }

    // 3. 存储无SN，生成新SN并保存
    String newSN = generateSN();
    if (newSN.isEmpty()) {
        LOG_ERROR("[DeviceSN] 初始化失败：生成SN失败");
        return false;
    }

    // 4. 保存新SN到存储（即使保存失败，仍返回true，内存中可临时使用）
    if (saveSNToStorage(newSN)) {
        s_deviceSN = newSN;
        return true;
    } else {
        LOG_WARN("[DeviceSN] 初始化警告：SN生成成功但保存失败，仅内存临时使用");
        s_deviceSN = newSN;
        return true;
    }
}

/**
 * 公开方法：获取设备SN
 */
String DeviceSN::getSN() {
    // 防呆：未初始化则自动触发初始化
    if (s_deviceSN.isEmpty()) {
        LOG_WARN("[DeviceSN] SN未初始化，自动触发初始化");
        init();
    }
    return s_deviceSN;
}

/**
 * 公开方法：检查是否存在已保存的SN
 */
bool DeviceSN::hasSavedSN() {
    // 先尝试读取存储（避免内存缓存与存储不一致）
    String savedSN = readSNFromStorage();
    return !savedSN.isEmpty();
}

/**
 * 公开方法：恢复出厂设置，清除已保存的SN
 */
void DeviceSN::factoryReset() {
    LOG_WARN("[DeviceSN] 执行出厂重置：清除已保存的SN");

    // 1. 清除内存缓存的SN
    s_deviceSN = "";

    // 2. 删除存储中的SN文件
    if (LittleFS.exists(DEVICE_SN_FILE_PATH)) {
        if (LittleFS.remove(DEVICE_SN_FILE_PATH)) {
            LOG_INFO("[DeviceSN] 已删除SN文件 | 路径: %s", DEVICE_SN_FILE_PATH);
        } else {
            LOG_ERROR("[DeviceSN] 删除SN文件失败 | 路径: %s", DEVICE_SN_FILE_PATH);
        }
    } else {
        LOG_INFO("[DeviceSN] 无已保存的SN文件，无需删除");
    }
}
