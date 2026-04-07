// LogUtil.h - 日志工具类，支持不同级别日志输出
#ifndef LOG_UTIL_H
#define LOG_UTIL_H

#include <Arduino.h>
#include "LogConfig.h"  // 包含日志配置文件
#include "LogBackend.h"  // 包含日志后端类

// 模块名宏定义，方便不同模块使用
// 如果没有指定模块名，默认为"UNKNOWN"
#ifndef LOG_MODULE_NAME
#define LOG_MODULE_NAME "UNKNOWN"
#endif

// 模块本地覆盖宏定义
// 这些宏允许在特定文件中本地覆盖全局日志配置
// 用法：
//   #define LOG_MODULE_NAME "MODULE_NAME"
//   #define LOG_MODULE_DISABLE 1  // 禁用当前模块所有日志
//   #define LOG_MODULE_ENABLE 0   // 禁用当前模块所有日志（与 DISABLE 效果相同）
#ifndef LOG_MODULE_DISABLE
#define LOG_MODULE_DISABLE 0
#endif
#ifndef LOG_MODULE_ENABLE
#define LOG_MODULE_ENABLE 1
#endif

// 简单的日志输出工具类
class LogUtil {
public:
  // 检查模块是否启用
  static bool isModuleEnabled(const char* module) {
    // 检查 LogConfig.h 中定义的模块开关
    if (strcmp(module, "PIR") == 0 && !LOG_MODULE_PIR) return false;
    if (strcmp(module, "SCREEN") == 0 && !LOG_MODULE_SCREEN) return false;
    if (strcmp(module, "WIFI") == 0 && !LOG_MODULE_WIFI) return false;
    if (strcmp(module, "SYSTEM") == 0 && !LOG_MODULE_SYSTEM) return false;
    if (strcmp(module, "KEY") == 0 && !LOG_MODULE_KEY) return false;
    if (strcmp(module, "IPS") == 0 && !LOG_MODULE_IPS) return false;
    if (strcmp(module, "GAS") == 0 && !LOG_MODULE_GAS) return false;
    if (strcmp(module, "BUZZER") == 0 && !LOG_MODULE_BUZZER) return false;
    if (strcmp(module, "HVAC") == 0 && !LOG_MODULE_HVAC) return false;
    // 默认启用未在配置中明确禁用的模块
    return true;
  }

  // 日志输出函数模板
  template<typename... Args>
  static void log(const char* level, const char* module, const char* format, Args... args) {
    if (!isModuleEnabled(module)) return;
    
    // 使用 LogBackend 进行日志输出，提高可扩展性
    LogBackend::log(level, module, format, args...);
  }
};

// 日志宏定义
// 全局日志开关控制所有日志
#ifdef LOG_ENABLE

  // INFO 级别日志
  #ifdef LOG_LEVEL_INFO
    // 检查本地覆盖：如果模块被禁用，则宏为空
    #if LOG_MODULE_DISABLE || !LOG_MODULE_ENABLE
      #define LOG_INFO(...) 
      #define LOG_INFO_MODULE(module, ...) 
    #else
      #define LOG_INFO(...) \
        LogUtil::log("INFO", LOG_MODULE_NAME, __VA_ARGS__)
      
      #define LOG_INFO_MODULE(module, ...) \
        LogUtil::log("INFO", module, __VA_ARGS__)
    #endif
  #else
    #define LOG_INFO(...) 
    #define LOG_INFO_MODULE(...) 
  #endif

  // DEBUG 级别日志
  #ifdef LOG_LEVEL_DEBUG
    // 检查本地覆盖：如果模块被禁用，则宏为空
    #if LOG_MODULE_DISABLE || !LOG_MODULE_ENABLE
      #define LOG_DEBUG(...) 
      #define LOG_DEBUG_MODULE(module, ...) 
    #else
      #define LOG_DEBUG(...) \
        LogUtil::log("DEBUG", LOG_MODULE_NAME, __VA_ARGS__)
      
      #define LOG_DEBUG_MODULE(module, ...) \
        LogUtil::log("DEBUG", module, __VA_ARGS__)
    #endif
  #else
    #define LOG_DEBUG(...) 
    #define LOG_DEBUG_MODULE(...) 
  #endif

  // WARN 级别日志
  #ifdef LOG_LEVEL_WARN
    // 检查本地覆盖：如果模块被禁用，则宏为空
    #if LOG_MODULE_DISABLE || !LOG_MODULE_ENABLE
      #define LOG_WARN(...) 
      #define LOG_WARN_MODULE(module, ...) 
    #else
      #define LOG_WARN(...) \
        LogUtil::log("WARN", LOG_MODULE_NAME, __VA_ARGS__)
      
      #define LOG_WARN_MODULE(module, ...) \
        LogUtil::log("WARN", module, __VA_ARGS__)
    #endif
  #else
    #define LOG_WARN(...) 
    #define LOG_WARN_MODULE(...) 
  #endif

  // ERROR 级别日志
  #ifdef LOG_LEVEL_ERROR
    // 检查本地覆盖：如果模块被禁用，则宏为空
    #if LOG_MODULE_DISABLE || !LOG_MODULE_ENABLE
      #define LOG_ERROR(...) 
      #define LOG_ERROR_MODULE(module, ...) 
    #else
      #define LOG_ERROR(...) \
        LogUtil::log("ERROR", LOG_MODULE_NAME, __VA_ARGS__)
      
      #define LOG_ERROR_MODULE(module, ...) \
        LogUtil::log("ERROR", module, __VA_ARGS__)
    #endif
  #else
    #define LOG_ERROR(...) 
    #define LOG_ERROR_MODULE(...) 
  #endif

#else
  // 全局日志关闭，所有日志宏为空
  #define LOG_INFO(...) 
  #define LOG_DEBUG(...) 
  #define LOG_WARN(...) 
  #define LOG_ERROR(...) 
  #define LOG_INFO_MODULE(...) 
  #define LOG_DEBUG_MODULE(...) 
  #define LOG_WARN_MODULE(...) 
  #define LOG_ERROR_MODULE(...) 
#endif

#endif  // LOG_UTIL_H


