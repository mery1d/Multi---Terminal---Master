#ifndef DEVICE_SN_H
#define DEVICE_SN_H

#include <Arduino.h>
#include <WiFi.h>
#include <LittleFS.h>
#include "../../include/Log/LogUtil.h"  // 复用现有日志工具

// 配置：SN 存储路径（与绑定码等配置文件同级，便于管理）
#define DEVICE_SN_FILE_PATH "/device_sn.dat"
// 配置：SN 固定前缀（确保设备标识唯一性）
#define DEVICE_SN_PREFIX "ESP8266_"

class DeviceSN {
public:
    /**
     * @brief 初始化设备SN（优先读存储，无则生成并保存）
     * @return bool 初始化结果（true=成功，false=失败）
     */
    static bool init();

    /**
     * @brief 获取设备SN（确保已初始化，未初始化则自动触发init）
     * @return String 设备唯一标识（空字符串=获取失败）
     */
    static String getSN();

    /**
     * @brief 检查是否存在已保存的SN
     * @return bool 存在状态（true=已保存，false=未保存）
     */
    static bool hasSavedSN();

    /**
     * @brief 恢复出厂设置：清除已保存的SN（用于重置场景）
     */
    static void factoryReset();

private:
    // 私有方法：生成新的SN（基于MAC地址，格式：前缀+无冒号MAC）
    static String generateSN();

    // 私有方法：从LittleFS读取已保存的SN
    static String readSNFromStorage();

    // 私有方法：将SN保存到LittleFS
    static bool saveSNToStorage(const String &sn);

    // 静态成员：内存缓存的SN（避免重复读写文件）
    static String s_deviceSN;
};

#endif  // DEVICE_SN_H
