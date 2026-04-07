// LogBackend.h - 日志后端类，负责具体的日志输出
#ifndef LOG_BACKEND_H
#define LOG_BACKEND_H

#include <Arduino.h>
#include <stdarg.h>  // 用于处理可变参数

class LogBackend {
public:
    // 初始化日志后端
    static void init();
    
    // 基础日志输出函数
    static void print(const char* msg);
    
    // 格式化日志输出函数（增强版）
    // 支持使用可变参数列表直接输出格式化日志
    static void printFormatted(const char* level, const char* module, const char* format, va_list args);
    
    // 快速日志输出函数（用于优化性能）
    // 支持与 printf 类似的格式化输出
    static void log(const char* level, const char* module, const char* format, ...);
};

#endif  // LOG_BACKEND_H
