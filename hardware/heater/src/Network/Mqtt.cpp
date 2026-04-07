// #include "../../include/Network/Mqtt.h"
// #include <ArduinoJson.h>
// #include "../../include/WiFi.h"
// #include "../../include/Network/DeviceSN.h"
// #include "../../include/Config/ProjectConfig.h"
// #include "../../include/Log/LogUtil.h"
// #include <LittleFS.h>
//
// // 绑定状态存储文件路径
// #define BIND_STATUS_FILE "/mqtt_bind_status.dat"
//
// // 全局变量
// static PubSubClient *mqttClient = nullptr;
// static IPS240 *displayPtr = nullptr;
// static DHT11Sensor *dht11Ptr = nullptr;
// static bool isDeviceBound = false; // 设备绑定状态
//
// // 基础主题定义
// const char *BASE_TOPIC_LIGHT_CONTROL = "light/control"; // 控制台灯的指令主题（设备订阅）
// const char *BASE_TOPIC_LIGHT_UPDATE = "light/update"; // 请求/触发灯状态上报（设备订阅）
// const char *BASE_TOPIC_SENSOR_UPDATE = "sensor/update"; // 请求/触发传感器数据上报（设备订阅）
// const char *BASE_TOPIC_LIGHT_STATE = "light/state"; // 灯状态上报主题（设备发布）
// const char *BASE_TOPIC_SENSOR_DATA = "sensor/data"; // 传感器数据上报主题（设备发布）
// const char *BASE_TOPIC_SCREEN_CONTROL = "screen/control"; // 控制屏幕（亮度、开关等）的主题（设备订阅）
// const char *BASE_TOPIC_SCREEN_UPDATE = "screen/update"; // 请求/触发屏幕状态上报（设备订阅）
// const char *BASE_TOPIC_SCREEN_STATE = "screen/state"; // 屏幕状态上报主题（设备发布）
// const char *BASE_TOPIC_DEVICE_HEARTBEAT = "device/heartbeat"; // 设备心跳上报主题（设备发布）
// const char *BASE_TOPIC_ALL_DATA_REPORT = "all/data/report"; // 设备全部数据上报主题（设备发布）
// const char *BASE_TOPIC_ALL_DATA_UPDATE = "all/data/update"; // 请求触发设备全部数据上报（设备订阅）
// const char *BASE_TOPIC_DEVICE_UNBIND = "device/unbind"; // 解绑指令主题（设备订阅）
//
//
// // ---------- 新增：绑定流程所需的静态变量 ----------
// static const unsigned long BIND_TIMEOUT_MS = 180 * 1000; // 绑定超时（180s）
// static String tempBindDownTopic = "";
// static String tempBindUpTopic = "";
// static volatile bool tempBindSuccess = false;
//
//
// // 心跳配置
// unsigned long heartbeatInterval = 15 * 1000;
// unsigned long lastHeartbeatTime = 0;
//
// // 从文件加载绑定状态
// static bool loadBoundStatus() {
//     if (LittleFS.exists(BIND_STATUS_FILE)) {
//         File file = LittleFS.open(BIND_STATUS_FILE, "r");
//         if (file) {
//             String content = file.readString();
//             file.close();
//             if (content == "1") {
//                 isDeviceBound = true;
//                 LOG_INFO("[MQTT-绑定状态] 从存储加载：已绑定");
//                 return true;
//             } else if (content == "0") {
//                 isDeviceBound = false;
//                 LOG_INFO("[MQTT-绑定状态] 从存储加载：未绑定");
//                 return true;
//             }
//         }
//         LOG_WARN("[MQTT-绑定状态] 存储文件格式无效，使用默认值：未绑定");
//     } else {
//         LOG_INFO("[MQTT-绑定状态] 未找到存储文件，使用默认值：未绑定");
//     }
//     isDeviceBound = false;
//     return false;
// }
//
// // 保存绑定状态到文件
// static void saveBoundStatus(bool bound) {
//     File file = LittleFS.open(BIND_STATUS_FILE, "w");
//     if (file) {
//         file.print(bound ? "1" : "0");
//         file.close();
//         LOG_INFO("[MQTT-绑定状态] 已保存到存储：%s", bound ? "已绑定" : "未绑定");
//     } else {
//         LOG_ERROR("[MQTT-绑定状态] 保存到存储失败！");
//     }
// }
//
// // 生成设备专属主题（使用DeviceSN模块）
// static String getDeviceTopic(const char *baseTopic) {
//     String deviceSN = DeviceSN::getSN();
//     if (deviceSN.isEmpty()) {
//         LOG_WARN("[MQTT-主题生成] deviceSN未初始化，临时使用基础主题: %s", baseTopic);
//         return String(baseTopic);
//     }
//     return "device/" + deviceSN + "/" + String(baseTopic);
// }
//
//
// // 发送心跳消息
// static void sendHeartbeat() {
//     // 未绑定设备，不上报心跳
//     if (!isDeviceBound) {
//         return;
//     }
//
//     unsigned long currentTime = millis();
//     if (currentTime - lastHeartbeatTime >= heartbeatInterval) {
//         lastHeartbeatTime = currentTime;
//
//         StaticJsonDocument<128> doc;
//         doc["device_sn"] = DeviceSN::getSN(); // 从模块获取SN
//         doc["timestamp"] = millis() / 1000;
//         doc["mqtt_connected"] = mqttClient->connected() ? 1 : 0;
//         doc["signal_strength"] = WiFi.RSSI();
//
//         String heartbeatJson;
//         serializeJson(doc, heartbeatJson);
//
//         String heartbeatTopic = getDeviceTopic(BASE_TOPIC_DEVICE_HEARTBEAT);
//         if (mqttClient->publish(heartbeatTopic.c_str(), heartbeatJson.c_str(), true)) {
//             LOG_INFO("[心跳] 上报成功 | SN: %s | 主题: %s | 内容: %s",
//                      DeviceSN::getSN().c_str(), heartbeatTopic.c_str(), heartbeatJson.c_str());
//         } else {
//             LOG_ERROR("[心跳] 上报失败 | SN: %s | 主题: %s",
//                       DeviceSN::getSN().c_str(), heartbeatTopic.c_str());
//         }
//     }
// }
//
// // 上报灯状态
// static void reportLightStatus() {
//     // 未绑定设备，不上报状态
//     if (!isDeviceBound) {
//         return;
//     }
//
//     if (!lightPtr || !mqttClient) {
//         LOG_ERROR("[MQTT-上报灯状态] 依赖对象为空（lightPtr=%p, mqttClient=%p）",
//                   (void*)lightPtr, (void*)mqttClient);
//         return;
//     }
//
//     String statusJson = lightPtr->getCurrentStatusJson();
//     String lightStateTopic = getDeviceTopic(BASE_TOPIC_LIGHT_STATE);
//     if (mqttClient->publish(lightStateTopic.c_str(), statusJson.c_str())) {
//         LOG_INFO("[MQTT-上报灯状态] 成功 | 主题: %s | 内容: %s",
//                  lightStateTopic.c_str(), statusJson.c_str());
//     } else {
//         LOG_ERROR("[MQTT-上报灯状态] 失败 | 主题: %s | 内容: %s | MQTT状态码: %d",
//                   lightStateTopic.c_str(), statusJson.c_str(), mqttClient->state());
//     }
// }
//
// // 上报温湿度数据
// static void reportSensorData() {
//     // 未绑定设备，不上报数据
//     if (!isDeviceBound) {
//         return;
//     }
//
//     if (!dht11Ptr || !mqttClient) {
//         LOG_ERROR("[MQTT-上报传感器] 依赖对象为空（dht11Ptr=%p, mqttClient=%p）",
//                   (void*)dht11Ptr, (void*)mqttClient);
//         return;
//     }
//
//     if (!dht11Ptr->isValid()) {
//         LOG_ERROR("[MQTT-上报传感器] DHT11传感器异常，无法读取数据");
//         return;
//     }
//
//     float temperature = dht11Ptr->getTemperature();
//     float humidity = dht11Ptr->getHumidity();
//
//     if (temperature < 0 || temperature > 50 || humidity < 20 || humidity > 90) {
//         LOG_WARN("[MQTT-上报传感器] 数据异常 | 温度: %.1f℃ | 湿度: %.1f%%RH",
//                  temperature, humidity);
//         return;
//     }
//
//     StaticJsonDocument<128> doc;
//     doc["temp"] = temperature;
//     doc["humi"] = humidity;
//     doc["ts"] = millis() / 1000;
//
//     String sensorJson;
//     serializeJson(doc, sensorJson);
//
//     String sensorDataTopic = getDeviceTopic(BASE_TOPIC_SENSOR_DATA);
//     if (mqttClient->publish(sensorDataTopic.c_str(), sensorJson.c_str())) {
//         LOG_INFO("[MQTT-上报传感器] 成功 | 主题: %s | 内容: %s",
//                  sensorDataTopic.c_str(), sensorJson.c_str());
//     } else {
//         LOG_ERROR("[MQTT-上报传感器] 失败 | 主题: %s | 内容: %s | MQTT状态码: %d",
//                   sensorDataTopic.c_str(), sensorJson.c_str(), mqttClient->state());
//     }
// }
//
// // 上报屏幕状态
// static void reportScreenStatus() {
//     // 未绑定设备，不上报状态
//     if (!isDeviceBound) {
//         return;
//     }
//
//     if (!displayPtr || !mqttClient) {
//         LOG_ERROR("[MQTT-上报屏幕状态] 依赖对象为空（displayPtr=%p, mqttClient=%p）",
//                   (void*)displayPtr, (void*)mqttClient);
//         return;
//     }
//     String screenInfoJson = displayPtr->getScreenInfoJson();
//     String screenStateTopic = getDeviceTopic(BASE_TOPIC_SCREEN_STATE);
//     if (mqttClient->publish(screenStateTopic.c_str(), screenInfoJson.c_str())) {
//         LOG_INFO("[MQTT-上报屏幕状态] 成功 | 主题: %s | 内容: %s",
//                  screenStateTopic.c_str(), screenInfoJson.c_str());
//     } else {
//         LOG_ERROR("[MQTT-上报屏幕状态] 失败 | 主题: %s | 内容: %s | MQTT状态码: %d",
//                   screenStateTopic.c_str(), screenInfoJson.c_str(), mqttClient->state());
//     }
// }
//
// // 上报整体数据（精简版 JSON）
// static void reportAllData() {
//     // 未绑定设备，不上报数据
//     if (!isDeviceBound) {
//         return;
//     }
//
//     if (!lightPtr || !dht11Ptr || !displayPtr || !mqttClient) {
//         LOG_ERROR("[MQTT-上报整体数据] 依赖对象为空（lightPtr=%p, dht11Ptr=%p, displayPtr=%p, mqttClient=%p）",
//                   (void*)lightPtr, (void*)dht11Ptr, (void*)displayPtr, (void*)mqttClient);
//         return;
//     }
//
//     StaticJsonDocument<256> doc; // 缓冲区缩小
//     doc["sn"] = DeviceSN::getSN(); // 设备 SN
//     doc["ts"] = millis() / 1000; // 时间戳
//
//     // 灯状态
//     JsonObject lightObj = doc.createNestedObject("l");
//     String lightJson = lightPtr->getCurrentStatusJson();
//     StaticJsonDocument<128> lightDoc;
//     deserializeJson(lightDoc, lightJson);
//     lightObj["on"] = lightDoc["isOn"] | 0;
//     lightObj["o1"] = lightDoc["isOn1"] | 0;
//     lightObj["o2"] = lightDoc["isOn2"] | 0;
//     lightObj["b"] = lightDoc["brightnessPercent"] | 0;
//     lightObj["m"] = lightDoc["mode"] | 0;
//
//     // 传感器数据
//     JsonObject sensorObj = doc.createNestedObject("s");
//     if (dht11Ptr->isValid()) {
//         float temp = dht11Ptr->getTemperature();
//         float humi = dht11Ptr->getHumidity();
//         if (temp >= 0 && temp <= 50 && humi >= 20 && humi <= 90) {
//             sensorObj["t"] = temp;
//             sensorObj["h"] = humi;
//             sensorObj["s"] = "n"; // normal
//         } else {
//             sensorObj["s"] = "a"; // abnormal
//             sensorObj["r"] = "o"; // out_of_range
//         }
//     } else {
//         sensorObj["s"] = "e"; // error
//         sensorObj["r"] = "i"; // invalid_sensor
//     }
//
//     // 屏幕状态
//     JsonObject screenObj = doc.createNestedObject("d");
//     screenObj["b"] = displayPtr->getNormalBrightness();
//     screenObj["a"] = displayPtr->isScreenActive() ? 1 : 0;
//     screenObj["d"] = displayPtr->getDimTime() / 1000;
//     screenObj["o"] = displayPtr->getOffTime() / 1000;
//     /*
//       精简后的 MQTT 上报 JSON 数据说明（用于减少数据长度）：
//
//       {
//         "sn": "ESP8266_ECFABCD4FBB2",  // 设备序列号（原 device_sn）
//         "ts": 122,                     // 时间戳（秒）（原 timestamp）
//
//         "l": {                         // 灯状态（原 light）
//           "on": 0,                     // 灯总开关（0=关，1=开）
//           "o1": 0,                      // 灯1开关（0=关，1=开）
//           "o2": 0,                      // 灯2开关（0=关，1=开）
//           "b": 50,                      // 亮度百分比（0~100）
//           "m": 2                        // 模式（原 mode）
//         },
//
//         "s": {                         // 传感器数据（原 sensor）
//           "t": 29.3,                    // 温度（℃）
//           "h": 57,                      // 湿度（%）
//           "s": "n"                      // 状态：n=normal正常, a=abnormal异常, e=error传感器错误
//         },
//
//         "d": {                         // 屏幕状态（原 screen）
//           "b": 70,                      // 屏幕亮度（0~100）
//           "a": 1,                       // 屏幕是否活跃（1=活跃, 0=未活跃）
//           "d": 60,                      // 屏幕自动变暗时间（秒）
//           "o": 120                      // 屏幕自动关闭时间（秒）
//         }
//       }
//
//       注：
//       - 通过缩短字段名，可显著减少 MQTT 消息长度，适合资源受限设备。
//       - 核心信息全部保留，包括设备 SN、灯状态、传感器数据、屏幕状态。
//     */
//
//     // 序列化并发布
//     String allDataJson;
//     serializeJson(doc, allDataJson);
//     String allDataTopic = getDeviceTopic(BASE_TOPIC_ALL_DATA_REPORT);
//
//     if (mqttClient->publish(allDataTopic.c_str(), allDataJson.c_str())) {
//         LOG_INFO("[MQTT-上报整体数据] 成功 | 主题: %s | 内容: %s",
//                  allDataTopic.c_str(), allDataJson.c_str());
//     } else {
//         LOG_ERROR("[MQTT-上报整体数据] 失败 | 主题: %s | 内容: %s | MQTT状态码: %d",
//                   allDataTopic.c_str(), allDataJson.c_str(), mqttClient->state());
//     }
// }
//
//
// // 初始化MQTT
// void MqttLight_Init(PubSubClient *client, LightController *light, IPS240Display *display, DHT11Sensor *dht11) {
//     // 参数校验
//     if (!client) LOG_ERROR("[MQTT-初始化] 参数错误：PubSubClient为空");
//     if (!light) LOG_ERROR("[MQTT-初始化] 参数错误：LightController为空");
//     if (!display) LOG_ERROR("[MQTT-初始化] 参数错误：IPS240Display为空");
//     if (!dht11) LOG_ERROR("[MQTT-初始化] 参数错误：DHT11Sensor为空");
//
//     if (!client || !light || !display || !dht11) {
//         LOG_ERROR("[MQTT-初始化] 初始化失败（参数不完整）");
//         return;
//     }
//
//     // 初始化依赖对象
//     mqttClient = client;
//     lightPtr = light;
//     displayPtr = display;
//     dht11Ptr = dht11;
//
//     // 初始化DeviceSN模块
//     if (!DeviceSN::init()) {
//         LOG_ERROR("[MQTT-初始化] DeviceSN初始化失败，可能影响MQTT功能");
//     } else {
//         LOG_INFO("[MQTT-初始化] 设备唯一标识 | SN: %s", DeviceSN::getSN().c_str());
//     }
//
//     // 加载绑定状态
//     loadBoundStatus();
//
//     // 设置MQTT服务器
//     LOG_INFO("[MQTT-初始化] 开始初始化 | MQTT服务器: %s:%d",
//              MQTT_SERVER_IP, MQTT_SERVER_PORT);
//     mqttClient->setServer(MQTT_SERVER_IP, MQTT_SERVER_PORT);
//
//     // 设置消息回调
//     mqttClient->setCallback([](char *topic, byte *payload, unsigned int length) {
//         String t = String(topic);
//         String p = "";
//         for (unsigned int i = 0; i < length && i < 512; i++) {
//             p += (char) payload[i];
//         }
//         LOG_DEBUG("[MQTT-接收消息] 主题: %s | 长度: %d | 内容: %s",
//                   t.c_str(), length, p.c_str());
//         MqttLight_OnMessage(t, p);
//     });
//
//     MqttLight_RegisterLightCallback(lightPtr);
//     MqttLight_RegisterScreenCallback(displayPtr);
//
//     LOG_INFO("[MQTT-初始化] 初始化完成（绑定状态: %s）", isDeviceBound ? "已绑定" : "未绑定");
// }
//
// // 处理灯控制指令
// static void handleControlMessage(const String &payload) {
//     if (!lightPtr || !displayPtr) {
//         LOG_ERROR("[MQTT-灯控制] 依赖对象为空（lightPtr=%p, displayPtr=%p）",
//                   (void*)lightPtr, (void*)displayPtr);
//         return;
//     }
//
//     StaticJsonDocument<256> doc;
//     DeserializationError err = deserializeJson(doc, payload);
//     if (err) {
//         LOG_ERROR("[MQTT-灯控制] JSON解析失败 | 错误: %s | 内容: %s",
//                   err.c_str(), payload.c_str());
//         return;
//     }
//
//     // 处理灯开关
//     if (doc.containsKey("Light_state")) {
//         int state = doc["Light_state"];
//         LOG_INFO("[MQTT-灯控制] 处理开关指令 | 目标状态: %s（%d）",
//                  (state == 1) ? "开启" : "关闭", state);
//         if (state == 1) {
//             if (!lightPtr->isOn) {
//                 lightPtr->turnOn();
//                 displayPtr->updateLightStatus(true);
//                 displayPtr->updateLightMode(lightPtr->getCurrentMode());
//                 displayPtr->updateLightBrightness(lightPtr->getCurrentBrightnessPercent());
//                 LOG_INFO("[MQTT-灯控制] 灯已开启");
//             } else {
//                 LOG_WARN("[MQTT-灯控制] 灯已处于开启状态");
//             }
//         } else if (state == 0) {
//             if (lightPtr->isOn) {
//                 lightPtr->turnOff();
//                 displayPtr->updateLightStatus(false);
//                 displayPtr->updateLightBrightness(0);
//                 displayPtr->updateLightMode(4);
//                 LOG_INFO("[MQTT-灯控制] 灯已关闭");
//             } else {
//                 LOG_WARN("[MQTT-灯控制] 灯已处于关闭状态");
//             }
//             return;
//         } else {
//             LOG_ERROR("[MQTT-灯控制] 开关指令无效 | 值: %d（允许0/1）", state);
//         }
//     }
//
//     // 处理灯模式
//     if (doc.containsKey("Mode")) {
//         int mode = doc["Mode"];
//         LOG_INFO("[MQTT-灯控制] 处理模式指令 | 目标模式: %d", mode);
//         if (mode >= 1 && mode <= 3) {
//             if (mode != lightPtr->getCurrentMode()) {
//                 lightPtr->setColorMode((LightColorMode) mode);
//                 displayPtr->updateLightMode(mode);
//                 LOG_INFO("[MQTT-灯控制] 模式已设为 %d", mode);
//             } else {
//                 LOG_WARN("[MQTT-灯控制] 已处于模式 %d", mode);
//             }
//         } else {
//             LOG_ERROR("[MQTT-灯控制] 模式指令无效 | 值: %d（允许0-2）", mode);
//         }
//     }
//
//     // 处理灯亮度
//     if (doc.containsKey("BrightnessPercent")) {
//         int brightness = doc["BrightnessPercent"];
//         LOG_INFO("[MQTT-灯控制] 处理亮度指令 | 目标亮度: %d%%", brightness);
//         if (brightness >= 0 && brightness <= 100) {
//             if (brightness != lightPtr->getCurrentBrightnessPercent()) {
//                 lightPtr->setBrightnessPercent(brightness);
//                 displayPtr->updateLightBrightness(brightness);
//                 LOG_INFO("[MQTT-灯控制] 亮度已设为 %d%%", brightness);
//             } else {
//                 LOG_WARN("[MQTT-灯控制] 已处于 %d%% 亮度", brightness);
//             }
//         } else {
//             LOG_ERROR("[MQTT-灯控制] 亮度指令无效 | 值: %d%%（允许0-100）", brightness);
//         }
//     }
// }
//
// // 处理屏幕控制指令
// static void handleScreenControlMessage(const String &payload) {
//     if (!displayPtr) {
//         LOG_ERROR("[MQTT-屏幕控制] displayPtr为空，无法处理指令");
//         return;
//     }
//
//     StaticJsonDocument<256> doc;
//     DeserializationError err = deserializeJson(doc, payload);
//     if (err) {
//         LOG_ERROR("[MQTT-屏幕控制] JSON解析失败 | 错误: %s | 内容: %s",
//                   err.c_str(), payload.c_str());
//         return;
//     }
//
//     // 处理屏幕亮度
//     if (doc.containsKey("brightness")) {
//         int brightness = doc["brightness"];
//         LOG_INFO("[MQTT-屏幕控制] 处理亮度指令 | 目标亮度: %d%%", brightness);
//         if (brightness >= 0 && brightness <= 100) {
//             displayPtr->resetInactivityTimer();
//             displayPtr->setBrightness(brightness);
//             LOG_INFO("[MQTT-屏幕控制] 亮度已设为 %d%%", brightness);
//         } else {
//             LOG_ERROR("[MQTT-屏幕控制] 亮度指令无效 | 值: %d%%（允许0-100）", brightness);
//         }
//     }
//
//     // 处理低亮延迟
//     if (doc.containsKey("dim_time_s")) {
//         int dimTimeS = doc["dim_time_s"];
//         unsigned long dimTimeMs = dimTimeS * 1000;
//         LOG_INFO("[MQTT-屏幕控制] 处理低亮延迟 | 目标时间: %d秒", dimTimeS);
//
//         if (dimTimeS >= 10 && dimTimeS <= 600) {
//             displayPtr->setDimTime(dimTimeMs);
//             displayPtr->resetInactivityTimer();
//             LOG_INFO("[MQTT-屏幕控制] 低亮延迟已设为 %d秒", dimTimeS);
//         } else {
//             LOG_ERROR("[MQTT-屏幕控制] 低亮延迟无效 | 值: %d秒（允许10-600）", dimTimeS);
//         }
//     }
//
//     // 处理熄灭延迟
//     if (doc.containsKey("off_time_s")) {
//         int offTimeS = doc["off_time_s"];
//         unsigned long offTimeMs = offTimeS * 1000;
//         LOG_INFO("[MQTT-屏幕控制] 处理熄灭延迟 | 目标时间: %d秒", offTimeS);
//
//         if (offTimeS >= 20 && offTimeS <= 900) {
//             if (offTimeS > (displayPtr->getDimTime() / 1000)) {
//                 displayPtr->setOffTime(offTimeMs);
//                 displayPtr->resetInactivityTimer();
//                 LOG_INFO("[MQTT-屏幕控制] 熄灭延迟已设为 %d秒", offTimeS);
//             } else {
//                 LOG_ERROR("[MQTT-屏幕控制] 熄灭延迟需大于低亮延迟（当前: %d秒）",
//                           (int)(displayPtr->getDimTime() / 1000));
//             }
//         } else {
//             LOG_ERROR("[MQTT-屏幕控制] 熄灭延迟无效 | 值: %d秒（允许20-900）", offTimeS);
//         }
//     }
//     // reportScreenStatus();
// }
//
//
//
// //注册屏幕状态回调函数
// void MqttLight_RegisterScreenCallback(IPS240 *display) {
//     if (!display) {
//         LOG_ERROR("[MQTT-注册回调] IPS240为空，注册失败");
//         return;
//     }
//
//     display->onStatusChanged = [](const String &statusJson) {
//         LOG_DEBUG("[MQTT-注册回调] 屏幕状态变化，触发上报 | 内容: %s", statusJson.c_str());
//         reportScreenStatus();
//     };
//     LOG_INFO("[MQTT-注册回调] 屏幕状态回调注册成功");
// }
//
// // 设置设备绑定状态（供外部调用）
// void MqttLight_SetBoundStatus(bool bound) {
//     if (isDeviceBound == bound) {
//         LOG_DEBUG("[MQTT-绑定状态] 状态未变，无需更新（当前：%s）", bound ? "已绑定" : "未绑定");
//         return;
//     }
//     isDeviceBound = bound;
//     saveBoundStatus(bound);
//
//     // 状态变化时的处理
//     if (!bound && mqttClient && mqttClient->connected()) {
//         mqttClient->disconnect(); // 未绑定时断开连接
//         LOG_INFO("[MQTT-绑定状态] 设备未绑定，已断开MQTT连接");
//     } else if (bound) {
//         LOG_INFO("[MQTT-绑定状态] 设备已绑定，准备启动MQTT服务");
//         // 绑定成功后尝试连接并订阅主题
//         if (mqttClient && !mqttClient->connected()) {
//             MqttLight_Reconnect();
//         }
//     }
// }
//
// // 获取当前绑定状态（供外部调用）
// bool MqttLight_GetBoundStatus() {
//     return isDeviceBound;
// }
//
// // 消息处理
// void MqttLight_OnMessage(const String &topic, const String &payload) {
//     // 未绑定设备，不处理消息
//     if (!isDeviceBound) {
//         return;
//     }
//
//     String topicLightControl = getDeviceTopic(BASE_TOPIC_LIGHT_CONTROL);
//     String topicLightUpdate = getDeviceTopic(BASE_TOPIC_LIGHT_UPDATE);
//     String topicSensorUpdate = getDeviceTopic(BASE_TOPIC_SENSOR_UPDATE);
//     String topicScreenControl = getDeviceTopic(BASE_TOPIC_SCREEN_CONTROL);
//     String topicScreenUpdate = getDeviceTopic(BASE_TOPIC_SCREEN_UPDATE);
//     String topicAllDataReport = getDeviceTopic(BASE_TOPIC_ALL_DATA_UPDATE);
//     String topicDeviceUnbind = getDeviceTopic(BASE_TOPIC_DEVICE_UNBIND);
//
//
//     if (topic == topicLightControl) {
//         LOG_INFO("[MQTT-消息处理] 收到灯控制指令 | 主题: %s | 内容: %s",
//                  topic.c_str(), payload.c_str());
//         handleControlMessage(payload);
//     } else if (topic == topicLightUpdate) {
//         LOG_INFO("[MQTT-消息处理] 收到灯状态更新请求 | 主题: %s | 触发上报",
//                  topic.c_str());
//         reportLightStatus();
//     } else if (topic == topicSensorUpdate) {
//         LOG_INFO("[MQTT-消息处理] 收到传感器数据更新请求 | 主题: %s | 触发上报",
//                  topic.c_str());
//         reportSensorData();
//     } else if (topic == topicScreenControl) {
//         LOG_INFO("[MQTT-消息处理] 收到屏幕控制指令 | 主题: %s | 内容: %s",
//                  topic.c_str(), payload.c_str());
//         handleScreenControlMessage(payload);
//     } else if (topic == topicScreenUpdate) {
//         LOG_INFO("[MQTT-消息处理] 收到屏幕状态更新请求 | 主题: %s | 触发上报",
//                  topic.c_str());
//         reportScreenStatus();
//     } else if (topic == topicAllDataReport) {
//         LOG_INFO("[MQTT-消息处理] 收到整体数据请求上报指令 | 主题: %s | 内容: %s | 触发全量上报",
//                  topic.c_str(), payload.c_str());
//         reportAllData();
//     } else if (topic == topicDeviceUnbind) {
//         LOG_INFO("[MQTT-消息处理] 收到解绑指令 | 主题: %s | 内容: %s | 触发解绑",
//                  topic.c_str(), payload.c_str());
//         MqttLight_SetBoundStatus(false);
//     } else {
//         LOG_WARN("[MQTT-消息处理] 收到非本设备主题 | 主题: %s | 内容: %s | 本设备专属前缀: device/%s/",
//                  topic.c_str(), payload.c_str(), DeviceSN::getSN().c_str());
//     }
// }
//
// // MQTT重连
// static void MqttLight_Reconnect() {
//     // 未绑定设备，不进行重连
//     if (!isDeviceBound) {
//         return;
//     }
//
//     if (WiFi.status() != WL_CONNECTED) {
//         LOG_WARN("[MQTT-重连] WiFi未连接（状态码: %d），跳过重连", WiFi.status());
//         return;
//     }
//
//     if (mqttClient->connected()) {
//         static unsigned long lastConnLogTime = 0;
//         if (millis() - lastConnLogTime > 60000) {
//             LOG_DEBUG("[MQTT-重连] 当前已连接 | MQTT状态码: %d", mqttClient->state());
//             lastConnLogTime = millis();
//         }
//         return;
//     }
//
//     static unsigned long lastReconnectAttempt = 0;
//     if (millis() - lastReconnectAttempt < 5000) {
//         return;
//     }
//     lastReconnectAttempt = millis();
//
//     String clientId = "GuanLian-Light-" + String(random(0xffff), HEX);
//     LOG_INFO("[MQTT-重连] 开始重连 | ClientID: %s", clientId.c_str());
//     if (mqttClient->connect(clientId.c_str())) {
//         LOG_INFO("[MQTT-重连] 重连成功 | ClientID: %s", clientId.c_str());
//         // 订阅设备专属主题
//         String topicLightControl = getDeviceTopic(BASE_TOPIC_LIGHT_CONTROL);
//         String topicLightUpdate = getDeviceTopic(BASE_TOPIC_LIGHT_UPDATE);
//         String topicSensorUpdate = getDeviceTopic(BASE_TOPIC_SENSOR_UPDATE);
//         String topicScreenControl = getDeviceTopic(BASE_TOPIC_SCREEN_CONTROL);
//         String topicScreenUpdate = getDeviceTopic(BASE_TOPIC_SCREEN_UPDATE);
//         String topicAllDataReport = getDeviceTopic(BASE_TOPIC_ALL_DATA_UPDATE);
//         String topicDeviceUnbind = getDeviceTopic(BASE_TOPIC_DEVICE_UNBIND);
//         mqttClient->subscribe(topicLightControl.c_str());
//         mqttClient->subscribe(topicLightUpdate.c_str());
//         mqttClient->subscribe(topicSensorUpdate.c_str());
//         mqttClient->subscribe(topicScreenControl.c_str());
//         mqttClient->subscribe(topicScreenUpdate.c_str());
//         mqttClient->subscribe(topicAllDataReport.c_str());
//         mqttClient->subscribe(topicDeviceUnbind.c_str());
//         LOG_INFO("[MQTT-重连] 订阅主题完成 | 已订阅: %s, %s, %s, %s, %s, %s, %s",
//                  topicLightControl.c_str(), topicLightUpdate.c_str(),
//                  topicSensorUpdate.c_str(), topicScreenControl.c_str(),
//                  topicScreenUpdate.c_str(), topicAllDataReport.c_str(),
//                  topicDeviceUnbind.c_str());
//     } else {
//         const char *errDesc = (mqttClient->state() == -2)
//                                   ? "连接超时"
//                                   : (mqttClient->state() == -4)
//                                         ? "用户名/密码错误"
//                                         : (mqttClient->state() == -5)
//                                               ? "连接被拒绝"
//                                               : "未知错误";
//         LOG_ERROR("[MQTT-重连] 重连失败 | ClientID: %s | 错误码: %d | 说明: %s",
//                   clientId.c_str(), mqttClient->state(), errDesc);
//     }
// }
//
// // MQTT主循环
// void MqttLight_Loop() {
//     // 未绑定设备，不执行MQTT相关操作
//     if (!isDeviceBound) {
//         return;
//     }
//
//     if (!mqttClient) {
//         LOG_ERROR("[MQTT-循环] PubSubClient未初始化，跳过循环");
//         return;
//     }
//     if (!lightPtr) {
//         LOG_ERROR("[MQTT-循环] LightController未初始化，跳过循环");
//         return;
//     }
//
//     MqttLight_Reconnect();
//     mqttClient->loop();
//     sendHeartbeat();
//
//     // 定期上报传感器数据
//     static unsigned long lastSensorReport = 0;
//     if (millis() - lastSensorReport > 30000) {
//         LOG_DEBUG("[MQTT-循环] 传感器数据定期上报触发");
//         reportSensorData();
//         lastSensorReport = millis();
//     }
//
//     // 定期上报整体数据
//     static unsigned long lastAllDataReport = 0;
//     if (millis() - lastAllDataReport > 60000) {
//         LOG_DEBUG("[MQTT-循环] 整体数据定期上报触发");
//         // reportAllData();
//         lastAllDataReport = millis();
//     }
// }
//
//
// // 绑定专用回调（收到临时下行主题的消息时判断 success 标识）
// static void mqttBindCallback(char *topic, byte *payload, unsigned int length) {
//     String t(topic);
//     String p;
//     p.reserve(length + 1);
//     for (unsigned int i = 0; i < length && i < 1024; ++i) {
//         p += (char) payload[i];
//     }
//     LOG_INFO("[MQTT-绑定回调] 主题: %s | 内容: %s", t.c_str(), p.c_str());
//
//     // 与后端约定：下行包含 "success" 或 JSON {"result":"success"} 即视为成功
//     if (t == tempBindDownTopic) {
//         if (p.indexOf("success") >= 0 || p.indexOf("\"result\":\"success\"") >= 0) {
//             tempBindSuccess = true;
//             LOG_INFO("[MQTT-绑定回调] 收到绑定成功消息");
//         }
//     }
// }
//
// // ---------- 新增：对外接口 - 启动一次设备绑定流程 ----------
// // 由 WiFiProvision 在配网成功后调用： MqttLight_StartDeviceBind(deviceBindCode);
// void MqttLight_StartDeviceBind(const String &bindCode) {
//     if (!mqttClient) {
//         LOG_ERROR("[MQTT-绑定] mqttClient 未初始化，无法绑定");
//         return;
//     }
//     if (WiFi.status() != WL_CONNECTED) {
//         LOG_ERROR("[MQTT-绑定] WiFi 未连接，无法绑定");
//         return;
//     }
//     if (bindCode.length() < 4) {
//         LOG_ERROR("[MQTT-绑定] 绑定码无效（长度需 >=4）: %s", bindCode.c_str());
//         return;
//     }
//     if (isDeviceBound) {
//         LOG_WARN("[MQTT-绑定] 设备已绑定，跳过绑定流程");
//         return;
//     }
//
//     // 生成临时主题
//     tempBindDownTopic = String("device/bind/") + bindCode + "/down";
//     tempBindUpTopic = String("device/bind/") + bindCode + "/up";
//     tempBindSuccess = false;
//
//     LOG_INFO("[MQTT-绑定] 启动绑定流程 | down=%s | up=%s", tempBindDownTopic.c_str(), tempBindUpTopic.c_str());
//
//     // 保存/恢复回调：由于原代码在 MqttLight_Init 中以 lambda 设置回调，这里恢复时也用相同 lambda
//     auto restoreNormalCallback = [&]() {
//         mqttClient->setCallback([](char *topic, byte *payload, unsigned int length) {
//             String t = String(topic);
//             String p = "";
//             for (unsigned int i = 0; i < length && i < 512; i++) {
//                 p += (char) payload[i];
//             }
//             LOG_DEBUG("[MQTT-接收消息] 主题: %s | 长度: %d | 内容: %s",
//                       t.c_str(), length, p.c_str());
//             MqttLight_OnMessage(t, p);
//         });
//     };
//
//     // 如果已连接，先断开以避免干扰
//     if (mqttClient->connected()) {
//         mqttClient->disconnect();
//         delay(300);
//     }
//
//     // 以临时 ClientID 连接（Bind-{SN}）
//     String tempClientId = String("Bind-") + DeviceSN::getSN();
//     LOG_INFO("[MQTT-绑定] 尝试临时连接 | ClientID=%s", tempClientId.c_str());
//     if (!mqttClient->connect(tempClientId.c_str())) {
//         LOG_ERROR("[MQTT-绑定] 临时连接失败 | state=%d", mqttClient->state());
//         restoreNormalCallback();
//         return;
//     }
//
//     // 切换到绑定专用回调并订阅下行主题
//     mqttClient->setCallback(mqttBindCallback);
//     if (!mqttClient->subscribe(tempBindDownTopic.c_str())) {
//         LOG_ERROR("[MQTT-绑定] 订阅下行主题失败: %s", tempBindDownTopic.c_str());
//         mqttClient->disconnect();
//         restoreNormalCallback();
//         return;
//     }
//
//     // 上报设备信息（SN + MAC）
//     {
//         StaticJsonDocument<128> doc;
//         doc["sn"] = DeviceSN::getSN();
//         doc["mac"] = WiFi.macAddress();
//         String devInfo;
//         serializeJson(doc, devInfo);
//         bool pubOk = mqttClient->publish(tempBindUpTopic.c_str(), devInfo.c_str(), true);
//         LOG_INFO("[MQTT-绑定] 上报设备信息到 %s | 成功: %d | 内容: %s",
//                  tempBindUpTopic.c_str(), pubOk, devInfo.c_str());
//     }
//
//     // 等待后端返回绑定结果（阻塞等待最多 BIND_TIMEOUT_MS）
//     unsigned long startMs = millis();
//     while (millis() - startMs < BIND_TIMEOUT_MS) {
//         mqttClient->loop();
//         if (tempBindSuccess) break;
//         delay(10);
//     }
//
//     // 清理：退订 & 断开
//     if (mqttClient->connected()) {
//         mqttClient->unsubscribe(tempBindDownTopic.c_str());
//         mqttClient->disconnect();
//     }
//
//     // 恢复正常回调（与初始化时一致）
//     restoreNormalCallback();
//
//     // 根据结果更新绑定状态（MqttLight_SetBoundStatus 内会持久化并触发连接逻辑）
//     if (tempBindSuccess) {
//         LOG_INFO("[MQTT-绑定] 绑定成功，更新设备状态为已绑定");
//         MqttLight_SetBoundStatus(true);
//     } else {
//         LOG_ERROR("[MQTT-绑定] 绑定失败或超时（%lums）", (unsigned long)(millis() - startMs));
//         MqttLight_SetBoundStatus(false);
//     }
// }
//
