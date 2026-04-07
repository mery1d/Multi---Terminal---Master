#ifndef LOG_CONFIG_H
#define LOG_CONFIG_H

/* ========== 全局日志总开关 ========== */
#define LOG_ENABLE   1   // 0 = 关闭所有日志

/* ========== 日志级别配置 ========== */
#define LOG_LEVEL_INFO   1
#define LOG_LEVEL_DEBUG  1   // 调试级日志
#define LOG_LEVEL_WARN   1
#define LOG_LEVEL_ERROR  1

/* ========== 模块级日志配置 ========== */
// 所有模块日志使用统一配置
#define LOG_MODULE_SYSTEM   1
#define LOG_MODULE_KEY      1   // KEY 模块日志开关
#define LOG_MODULE_BUTTON   0   // BUTTON 模块日志开关

/* ========== 是否打印时间戳 ========== */
#define LOG_WITH_TIMESTAMP  1

/* ========== 是否打印模块名 ========== */
#define LOG_WITH_MODULE     1

#endif // LOG_CONFIG_H



