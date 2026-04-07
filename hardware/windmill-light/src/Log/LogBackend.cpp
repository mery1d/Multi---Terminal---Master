// LogBackend.cpp - 日志后端实现
#include <Arduino.h>
#include "Log/LogBackend.h"
#include "Log/LogConfig.h"

// 初始化日志后端
void LogBackend::init() {
    // 初始化串口
    Serial.begin(115200);
    while (!Serial) {
        // 等待串口初始化完成
        yield();
    }
    Serial.println("日志系统初始化完成");
}

// 基础日志输出函数
void LogBackend::print(const char* msg) {
    Serial.print(msg);
}

// 格式化日志输出函数
void LogBackend::printFormatted(const char* level, const char* module, const char* format, va_list args) {
    // 输出时间戳（如果配置了）
    #if LOG_WITH_TIMESTAMP
        unsigned long now = millis();
        unsigned long seconds = now / 1000;
        unsigned long milliseconds = now % 1000;
        Serial.printf("[%lu.%03lu] ", seconds, milliseconds);
    #endif
    
    // 输出模块名（如果配置了）
    #if LOG_WITH_MODULE
        Serial.printf("[%s] ", module);
    #endif
    
    // 输出日志级别
    Serial.printf("[%s] ", level);
    
    // 输出格式化消息
    char buffer[256];
    vsnprintf(buffer, sizeof(buffer), format, args);
    Serial.println(buffer);
}

// 快速日志输出函数
void LogBackend::log(const char* level, const char* module, const char* format, ...) {
    va_list args;
    va_start(args, format);
    printFormatted(level, module, format, args);
    va_end(args);
}