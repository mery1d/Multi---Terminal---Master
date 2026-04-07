#include "../include/Log/LogBackend.h"

// 初始化日志后端
void LogBackend::init() {
    Serial.begin(115200);
    // 可以在这里添加其他初始化代码，如文件系统日志初始化等
}

// 基础日志输出函数
void LogBackend::print(const char* msg) {
    Serial.println(msg);
}

// 格式化日志输出函数（增强版）
void LogBackend::printFormatted(const char* level, const char* module, const char* format, va_list args) {
    // 构建日志前缀
    Serial.print('[');
    Serial.print(level);
    Serial.print("][");
    Serial.print(module);
    Serial.print("] ");
    
    // 使用 vsprintf 将格式化字符串写入缓冲区
    char buffer[256];  // 定义足够大的缓冲区
    vsnprintf(buffer, sizeof(buffer), format, args);
    
    // 输出格式化后的字符串
    Serial.println(buffer);
}

// 快速日志输出函数（用于优化性能）
void LogBackend::log(const char* level, const char* module, const char* format, ...) {
    va_list args;
    va_start(args, format);
    printFormatted(level, module, format, args);
    va_end(args);
}
