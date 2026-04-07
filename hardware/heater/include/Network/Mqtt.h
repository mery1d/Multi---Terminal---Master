// #ifndef MQTT_H
// #define MQTT_H
//
//
// #include <PubSubClient.h>
// #include "Hardware/Light.h"
// #include "Hardware/IPS240Display.h"
// #include "Hardware/DHT11Sensor.h"
// #include "Network/WiFiProvision.h"
//
// // 初始化 MQTT 灯模块
// void MqttLight_Init(PubSubClient *client, LightController *light, IPS240Display *display, DHT11Sensor *dht11);
//
// // 非阻塞循环，放在 loop() 中
// void MqttLight_Loop();
//
// // MQTT 消息回调
// void MqttLight_OnMessage(const String &topic, const String &payload);
//
//
//
// void MqttLight_RegisterScreenCallback(IPS240 *display);
//
// // 设置设备绑定状态（供外部调用）
// void MqttLight_SetBoundStatus(bool bound);
//
// // 获取当前绑定状态（供外部调用）
// bool MqttLight_GetBoundStatus();
//
// void MqttLight_StartDeviceBind(const String &bindCode);
//
// // 函数声明（确保编译顺序正确）
// static String getDeviceTopic(const char *baseTopic); // 生成设备专属主题
// static void handleControlMessage(const String &payload);
//
// static void handleScreenControlMessage(const String &payload);
//
// static void reportLightStatus();
//
// static void reportSensorData();
//
// static void reportScreenStatus();
//
// static void reportAllData(); // 新增：上报整体数据（灯+传感器+屏幕）
// static void MqttLight_Reconnect();
//
// static void sendHeartbeat();
//
// #endif
