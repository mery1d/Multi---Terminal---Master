#ifndef LOG_CONFIG_H
#define LOG_CONFIG_H

/* ========== ȫ����־�ܿ��� ========== */
#define LOG_ENABLE   1   // 0 = �ر�������־

/* ========== ��־���𿪹� ========== */
#define LOG_LEVEL_INFO   1
#define LOG_LEVEL_DEBUG  0   // �����潨���
#define LOG_LEVEL_WARN   1
#define LOG_LEVEL_ERROR  1

/* ========== ģ�鼶��־���� ========== */
// ������ģ�鶼������ͳһ����
#define LOG_MODULE_PIR      1
#define LOG_MODULE_SCREEN   1
#define LOG_MODULE_WIFI     0
#define LOG_MODULE_SYSTEM   1
#define LOG_MODULE_KEY      1   // KEY 模块日志开关
#define LOG_MODULE_IPS      1   // IPS 屏幕模块日志开关
#define LOG_MODULE_GAS      1   // 烟雾传感器模块日志开关
#define LOG_MODULE_BUZZER   1   // 蜂鸣器模块日志开关
#define LOG_MODULE_HVAC     1   // 加热通风模块日志开关
#define LOG_MODULE_SMART_TEMP 1 // 智能温度控制器模块日志开关

/* ========== �Ƿ��ӡʱ��� ========== */
#define LOG_WITH_TIMESTAMP  1

/* ========== �Ƿ��ӡģ���� ========== */
#define LOG_WITH_MODULE     1

#endif // LOG_CONFIG_H



