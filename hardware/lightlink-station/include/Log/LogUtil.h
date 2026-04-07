// LogUtil.h - 日志工具类，支持不同级别日志输出
#ifndef LOG_UTIL_H
#define LOG_UTIL_H

#include <Arduino.h>

// 日志总开关：取消注释开启日志，注释关闭所有日志
#define ENABLE_LOG  // 开启日志（关闭时注释此行）

// 日志级别控制：可以单独开启/关闭某类日志
#ifdef ENABLE_LOG
#define ENABLE_LOG_INFO    // 信息日志开关
#define ENABLE_LOG_DEBUG   // 调试日志开关（发布时建议关闭）
#define ENABLE_LOG_WARN    // 警告日志开关
#define ENABLE_LOG_ERROR   // 错误日志开关（建议始终开启）
#endif

// 条件编译：根据开关定义日志函数
#ifdef ENABLE_LOG_INFO
#define LOG_INFO(...)    { Serial.print("[INFO] ");  \
Serial.printf(__VA_ARGS__); \
Serial.println(); }
#else
#define LOG_INFO(...)
#endif

#ifdef ENABLE_LOG_DEBUG
#define LOG_DEBUG(...)   { Serial.print("[DEBUG] "); \
Serial.printf(__VA_ARGS__); \
Serial.println(); }
#else
#define LOG_DEBUG(...)
#endif

#ifdef ENABLE_LOG_WARN
#define LOG_WARN(...)    { Serial.print("[WARN] ");  \
Serial.printf(__VA_ARGS__); \
Serial.println(); }
#else
#define LOG_WARN(...)
#endif

#ifdef ENABLE_LOG_ERROR
#define LOG_ERROR(...)   { Serial.print("[ERROR] "); \
Serial.printf(__VA_ARGS__); \
Serial.println(); }
#else
#define LOG_ERROR(...)
#endif

#endif  // LOG_UTIL_H
