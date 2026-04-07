// 测试日志禁用功能
#define LOG_MODULE_NAME "TEST"
#define LOG_MODULE_DISABLE 1  // 禁用当前模块的日志

#include "../include/Log/LogUtil.h"

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  // 这些日志应该不会输出，因为 LOG_MODULE_DISABLE 被设置为 1
  LOG_INFO("这条 INFO 日志应该不会输出");
  LOG_DEBUG("这条 DEBUG 日志应该不会输出");
  LOG_WARN("这条 WARN 日志应该不会输出");
  LOG_ERROR("这条 ERROR 日志应该不会输出");
  
  Serial.println("日志测试完成");
}

void loop() {
}