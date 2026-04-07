#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <LittleFS.h>
#include <PubSubClient.h>

#include "Network/mqtt.h"
#include "Network/WiFiProvision.h"
#include "Device/DeviceSN.h"     // 需提供 DeviceSN::getSN()
#include "Hardware/Light.h"
#include "Hardware/IPS240Display.h"
#include "Hardware/DHT11Sensor.h"

// ===================== 常量与文件路径 =====================
static const char *kBindStatusFile = "/mqtt_bind_status.dat"; // "1"=已绑定, "0"=未绑定
static const uint32_t HEARTBEAT_INTERVAL_MS = 10 * 1000; // 心跳间隔
static const uint32_t SENSOR_REPORT_MS = 10 * 1000; // 传感器上报间隔
static const uint32_t BIND_TIMEOUT_MS = 30 * 1000; // 绑定超时
// 绑定临时主题： device/bind/{code}/up / down

// ===================== 模块内静态状态 =====================
static PubSubClient *s_client = nullptr;
static LightController *s_light = nullptr;
static IPS240Display *s_display = nullptr;
static DHT11Sensor *s_dht11 = nullptr;

typedef std::function<void(char *, uint8_t *, unsigned int)> MqttCbFn;
static MqttCbFn s_originalMqttCb = nullptr; // 正常业务回调（保存/恢复）

static bool s_isDeviceBound = false; // 持久化绑定状态
static bool s_lastMqttConnected = false;

static uint32_t s_lastHeartbeatMs = 0;
static uint32_t s_lastReportMs = 0;

// 绑定流程相关
static String s_tempBindDownTopic;
static String s_tempBindUpTopic;
static bool s_isBindWaiting = false;
static bool s_isBindSuccess = false;
static uint32_t s_bindWaitStartMs = 0;

// ===================== 辅助函数声明 =====================
static String getDeviceTopic(const char *baseTopic);

static void s_mqttNormalCallback(char *topic, uint8_t *payload, unsigned int len);

static void s_mqttBindTempCallback(char *topic, uint8_t *payload, unsigned int len);

static void handleControlMessage(const String &payload);

static void handleScreenControlMessage(const String &payload);

static void reportLightStatus();

static void reportSensorData();

static void reportScreenStatus();

static void reportAllData();

static void sendHeartbeat();

static void persistBoundStatus(bool bound);

static bool readBoundStatus(bool &outBound);

// ===================== 工具实现 =====================
static String getDeviceTopic(const char *base) {
    // device/{SN}/{base}
    String sn = DeviceSN::getSN();
    String t = "device/";
    t += sn;
    t += "/";
    t += base;
    return t;
}

static void persistBoundStatus(bool bound) {
    if (!LittleFS.begin()) {
        LOG_ERROR("[MQTT-绑定持久化] 文件系统初始化失败");
        return;
    }
    File f = LittleFS.open(kBindStatusFile, "w");
    if (!f) {
        LOG_ERROR("[MQTT-绑定持久化] 打开文件失败: %s", kBindStatusFile);
        return;
    }
    f.println(bound ? "1" : "0");
    f.close();
    LOG_INFO("[MQTT-绑定持久化] 写入成功: %d", (int)bound);
}

static bool readBoundStatus(bool &outBound) {
    if (!LittleFS.begin()) {
        LOG_ERROR("[MQTT-读取绑定] 文件系统初始化失败");
        return false;
    }
    if (!LittleFS.exists(kBindStatusFile)) {
        LOG_WARN("[MQTT-读取绑定] 未找到文件，视为未绑定");
        return false;
    }
    File f = LittleFS.open(kBindStatusFile, "r");
    if (!f) {
        LOG_ERROR("[MQTT-读取绑定] 打开文件失败: %s", kBindStatusFile);
        return false;
    }
    String s = f.readStringUntil('\n');
    s.trim();
    f.close();
    outBound = (s == "1");
    LOG_INFO("[MQTT-读取绑定] 当前状态: %s", outBound ? "已绑定" : "未绑定");
    return true;
}

// ===================== 对外接口实现 =====================
void MqttLight_Init(PubSubClient *client,
                    LightController *light,
                    IPS240Display *display,
                    DHT11Sensor *dht11) {
    s_client = client;
    s_light = light;
    s_display = display;
    s_dht11 = dht11;

    // 设置正常业务回调
    s_client->setCallback(s_mqttNormalCallback);

    // 初始化时加载绑定状态
    MqttLight_LoadBoundStatus();

    // 如果已绑定并且 WiFi 已连，尝试建立业务连接
    if (s_isDeviceBound && WiFi.status() == WL_CONNECTED) {
        MqttLight_Reconnect();
    }
}

void MqttLight_LoadBoundStatus() {
    bool b = false;
    if (readBoundStatus(b)) {
        s_isDeviceBound = b;
    } else {
        s_isDeviceBound = false;
    }
}

void MqttLight_SetBoundStatus(bool bound) {
    if (s_isDeviceBound == bound) {
        LOG_INFO("[MQTT-绑定状态] 状态未变化: %s", bound ? "已绑定" : "未绑定");
        persistBoundStatus(s_isDeviceBound);
        return;
    }
    s_isDeviceBound = bound;
    persistBoundStatus(s_isDeviceBound);

    if (s_isDeviceBound) {
        LOG_INFO("[MQTT-绑定状态] 绑定成功，启动正常MQTT服务");
        if (WiFi.status() == WL_CONNECTED) {
            MqttLight_Reconnect();
            reportAllData(); // 上线主动上报一次
            s_lastHeartbeatMs = 0; // 立即心跳
            s_lastReportMs = 0; // 立即上报
        }
    } else {
        LOG_WARN("[MQTT-绑定状态] 未绑定/解绑，关闭MQTT业务");
        if (s_client && s_client->connected()) {
            s_client->disconnect();
        }
    }
}

bool MqttLight_GetBoundStatus() {
    return s_isDeviceBound;
}

void MqttLight_Loop() {
    if (!s_client) return;

    // 维持 MQTT 客户端循环
    s_client->loop();

    // 业务连接管理（仅在已绑定状态下维持）
    if (s_isDeviceBound && WiFi.status() == WL_CONNECTED && !s_client->connected()) {
        MqttLight_Reconnect();
    }

    // 连接状态变化日志
    bool nowConn = s_client->connected();
    if (nowConn != s_lastMqttConnected) {
        s_lastMqttConnected = nowConn;
        if (nowConn) {
            LOG_INFO("[MQTT-业务] 已连接");
        } else {
            LOG_WARN("[MQTT-业务] 连接断开");
        }
    }

    // 已绑定且连接正常时做周期任务
    if (s_isDeviceBound && nowConn) {
        uint32_t now = millis();
        if (now - s_lastHeartbeatMs >= HEARTBEAT_INTERVAL_MS) {
            s_lastHeartbeatMs = now;
            sendHeartbeat();
        }
        if (now - s_lastReportMs >= SENSOR_REPORT_MS) {
            s_lastReportMs = now;
            reportSensorData();
            reportLightStatus();
            reportScreenStatus();
        }
    }

    // 如果处于绑定等待，也要检查超时（绑定阶段是临时回调里 loop 驱动）
    if (s_isBindWaiting) {
        if (millis() - s_bindWaitStartMs > BIND_TIMEOUT_MS) {
            s_isBindWaiting = false;
            LOG_ERROR("[MQTT-绑定] 超时未收到后端成功消息");
            MqttLight_SetBoundStatus(false);
            // 清理：退订 + 断开 + 恢复回调
            if (s_client->connected() && s_tempBindDownTopic.length()) {
                s_client->unsubscribe(s_tempBindDownTopic.c_str());
            }
            s_client->disconnect();
            if (s_originalMqttCb) s_client->setCallback(s_originalMqttCb);
        }
    }
}

void MqttLight_Reconnect() {
    if (!s_client) return;
    if (s_client->connected()) return;
    if (WiFi.status() != WL_CONNECTED) return;

    // 业务 ClientID：Dev-{SN}
    String clientId = "Dev-";
    clientId += DeviceSN::getSN();

    LOG_INFO("[MQTT-业务] 开始连接，ClientID=%s", clientId.c_str());

    if (!s_client->connect(clientId.c_str())) {
        LOG_ERROR("[MQTT-业务] 连接失败，state=%d", s_client->state());
        return;
    }

    // 订阅业务主题
    String tCtrl = getDeviceTopic("control"); // 灯光控制
    String tScreen = getDeviceTopic("screen/control"); // 屏幕控制
    String tReq = getDeviceTopic("request"); // 请求（例如“上报全部”）

    bool ok1 = s_client->subscribe(tCtrl.c_str());
    bool ok2 = s_client->subscribe(tScreen.c_str());
    bool ok3 = s_client->subscribe(tReq.c_str());

    LOG_INFO("[MQTT-业务] 订阅 %s: %d", tCtrl.c_str(), ok1);
    LOG_INFO("[MQTT-业务] 订阅 %s: %d", tScreen.c_str(), ok2);
    LOG_INFO("[MQTT-业务] 订阅 %s: %d", tReq.c_str(), ok3);
}

// 启动一次“设备-用户绑定”流程（按你的流程 3.x 实现）
// 由 WiFiProvision 在配网成功后调用，并传入绑定码
void MqttLight_StartDeviceBind(const String &bindCode) {
    if (!s_client) {
        LOG_ERROR("[MQTT-绑定] MQTT 客户端未初始化");
        return;
    }
    if (WiFi.status() != WL_CONNECTED) {
        LOG_ERROR("[MQTT-绑定] WiFi 未连接，无法绑定");
        return;
    }
    if (bindCode.length() < 4) {
        LOG_ERROR("[MQTT-绑定] 绑定码无效");
        return;
    }
    if (s_isDeviceBound) {
        LOG_WARN("[MQTT-绑定] 设备已绑定，跳过");
        return;
    }

    // 生成临时主题
    s_tempBindDownTopic = "device/bind/" + bindCode + "/down";
    s_tempBindUpTopic = "device/bind/" + bindCode + "/up";

    // 保存原有回调
    s_originalMqttCb = s_client->getCallback();

    // 如已有连接，先断开（避免业务回调干扰）
    if (s_client->connected()) {
        s_client->disconnect();
        delay(300);
    }

    // 用临时 ClientID 连接
    String tempId = "Bind-";
    tempId += String(ESP.getChipId(), HEX);
    LOG_INFO("[MQTT-绑定] 临时连接中，ClientID=%s", tempId.c_str());

    if (!s_client->connect(tempId.c_str())) {
        LOG_ERROR("[MQTT-绑定] 连接失败，state=%d", s_client->state());
        // 恢复正常回调
        if (s_originalMqttCb) s_client->setCallback(s_originalMqttCb);
        return;
    }

    // 切换绑定专用回调并订阅下行
    s_client->setCallback(s_mqttBindTempCallback);
    if (!s_client->subscribe(s_tempBindDownTopic.c_str())) {
        LOG_ERROR("[MQTT-绑定] 订阅失败: %s", s_tempBindDownTopic.c_str());
        s_client->disconnect();
        if (s_originalMqttCb) s_client->setCallback(s_originalMqttCb);
        return;
    }

    // 上报设备信息（SN + MAC），供后端完成“绑定码→设备”的关联
    String sn = DeviceSN::getSN();
    String mac = WiFi.macAddress();
    String payload = String("{\"sn\":\"") + sn + "\",\"mac\":\"" + mac + "\"}";
    bool pubOk = s_client->publish(s_tempBindUpTopic.c_str(), payload.c_str(), true);
    LOG_INFO("[MQTT-绑定] 上报设备信息到 %s: %d, payload=%s",
             s_tempBindUpTopic.c_str(), pubOk, payload.c_str());

    // 等待绑定结果
    s_isBindWaiting = true;
    s_isBindSuccess = false;
    s_bindWaitStartMs = millis();

    // 轮询等待（非阻塞式 loop 驱动）
    uint32_t start = millis();
    while (millis() - start < BIND_TIMEOUT_MS) {
        s_client->loop();
        if (s_isBindSuccess) break;
        delay(10);
    }

    // 清理：退订并断开
    if (s_client->connected()) {
        s_client->unsubscribe(s_tempBindDownTopic.c_str());
        s_client->disconnect();
    }
    s_isBindWaiting = false;

    // 恢复正常业务回调
    if (s_originalMqttCb) s_client->setCallback(s_originalMqttCb);

    if (s_isBindSuccess) {
        LOG_INFO("[MQTT-绑定] 成功，更新绑定状态并启动业务");
        MqttLight_SetBoundStatus(true);
    } else {
        LOG_ERROR("[MQTT-绑定] 失败或超时");
        MqttLight_SetBoundStatus(false);
    }
}

// ===================== 回调实现 =====================
// 正常业务回调：分发到不同的处理逻辑
static void s_mqttNormalCallback(char *topic, uint8_t *payload, unsigned int len) {
    String t(topic);
    String p;
    p.reserve(len + 1);
    for (unsigned int i = 0; i < len; ++i) p += (char) payload[i];

    // 日志
    // LOG_INFO("[MQTT-业务] 收到: %s -> %s", t.c_str(), p.c_str());

    String tCtrl = getDeviceTopic("control");
    String tScreen = getDeviceTopic("screen/control");
    String tReq = getDeviceTopic("request");

    if (t == tCtrl) {
        handleControlMessage(p);
    } else if (t == tScreen) {
        handleScreenControlMessage(p);
    } else if (t == tReq) {
        // 简单协议：如果payload为 "report_all" 则上报全部
        if (p.indexOf("report_all") >= 0) {
            reportAllData();
        }
    } else {
        // 其他主题忽略或按需扩展
    }
}

// 绑定专用回调：判断是否包含 "success"
static void s_mqttBindTempCallback(char *topic, uint8_t *payload, unsigned int len) {
    String t(topic);
    String p;
    p.reserve(len + 1);
    for (unsigned int i = 0; i < len; ++i) p += (char) payload[i];

    LOG_INFO("[MQTT-绑定] 收到下行: %s -> %s", t.c_str(), p.c_str());

    if (t == s_tempBindDownTopic) {
        // 与后端约定：包含 "success" 即绑定成功；可替换为 JSON 判断
        if (p.indexOf("success") >= 0) {
            s_isBindSuccess = true;
        }
    }
}

// ===================== 业务处理 =====================
static void handleControlMessage(const String &payload) {
    if (!s_light) return;

    // 兼容简单文本协议：on/off, brightness:0-100, mode:0-2
    if (payload.equalsIgnoreCase("on")) {
        s_light->turnOn();
    } else if (payload.equalsIgnoreCase("off")) {
        s_light->turnOff();
    } else if (payload.startsWith("brightness:")) {
        int val = payload.substring(String("brightness:").length()).toInt();
        val = constrain(val, 0, 100);
        s_light->setBrightness(val);
    } else if (payload.startsWith("mode:")) {
        int m = payload.substring(String("mode:").length()).toInt();
        s_light->setMode(m);
    }
    reportLightStatus();
}

static void handleScreenControlMessage(const String &payload) {
    if (!s_display) return;

    // 简单文本协议：screen:on/off, screen:brightness:0-100, text:xxxx
    if (payload.equalsIgnoreCase("on")) {
        s_display->screenOn();
    } else if (payload.equalsIgnoreCase("off")) {
        s_display->screenOff();
    } else if (payload.startsWith("brightness:")) {
        int v = payload.substring(String("brightness:").length()).toInt();
        v = constrain(v, 0, 100);
        s_display->setBrightness(v);
    } else if (payload.startsWith("text:")) {
        s_display->updateText(payload.substring(5));
    }
    reportScreenStatus();
}

// ===================== 上报 =====================
static void reportLightStatus() {
    if (!s_client) return;
    String topic = getDeviceTopic("status/light");
    String payload = s_light
                         ? String("{\"on\":") + (s_light->isOn() ? "true" : "false") +
                           ",\"brightness\":" + s_light->getBrightness() +
                           ",\"mode\":" + s_light->getMode() + "}"
                         : String("{\"on\":false}");
    s_client->publish(topic.c_str(), payload.c_str(), true);
}

static void reportScreenStatus() {
    if (!s_client) return;
    String topic = getDeviceTopic("status/screen");
    // 简化：仅演示几个字段
    String payload = String("{\"on\":") + (s_display ? (s_display->isOn() ? "true" : "false") : "false") + "}";
    s_client->publish(topic.c_str(), payload.c_str(), true);
}

static void reportSensorData() {
    if (!s_client) return;
    String topic = getDeviceTopic("status/sensor");
    float t = 0, h = 0;
    if (s_dht11) {
        s_dht11->read(t, h);
    }
    String payload = String("{\"temp\":") + String(t, 1) + ",\"humi\":" + String(h, 1) + "}";
    s_client->publish(topic.c_str(), payload.c_str(), true);
}

static void reportAllData() {
    reportLightStatus();
    reportScreenStatus();
    reportSensorData();
}

static void sendHeartbeat() {
    if (!s_client) return;
    String topic = getDeviceTopic("heartbeat");
    String payload = String("{\"uptime\":") + String(millis()) + "}";
    s_client->publish(topic.c_str(), payload.c_str(), false);
}
