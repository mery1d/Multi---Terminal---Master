#include "Arduino.h"
#include "Network/WiFiProvision.h"
#include "Network/BlinkerHandler.h"
#include "Hardware/Key.h"
#include "Hardware/Light.h"
#include "Hardware/IPS240Display.h"
#include "DhtWeatherTimer/DhtWerahterTimer.h"
#include "Network/Mqtt.h"
#include "Hardware/DHT11Sensor.h"
#include "Log/LogUtil.h"

// 全局对象
LightController Light;
IPS240Display IPS;
DHT11Sensor dht11(D4);
WiFiClient wifiClient;
PubSubClient mqttClientInstance(wifiClient);
WiFiProvision *wifiProvision = WiFiProvision::getInstance();


void setup() {
    Serial.begin(115200);
    delay(100);
    LOG_INFO("=== 设备启动（离线优先模式）===");

    // 初始化显示屏
    IPS.updateText("System Loading...");
    delay(700);

    // 初始化 WiFi 配网模块
    wifiProvision->begin();
    IPS.updateText("WiFi Config...");
    delay(700); // 可短暂延迟让用户看到

    // 初始化灯光和显示模块
    BlinkerHandler_Init(&Light, &IPS);
    IPS.updateText("Initializing Light Module...");
    delay(700);

    // 初始化按键
    Keys_Init(&Light, &IPS);
    IPS.updateText("Keys Init...");
    delay(700);

    // 初始化温湿度采集
    DhtWeatherTimer_Init(&IPS, &dht11);
    IPS.updateText("Temperature Sensor...");
    delay(700);

    // 初始化 MQTT
    MqttLight_Init(&mqttClientInstance, &Light, &IPS, &dht11);
    IPS.updateText("MQTT Module...");
    delay(700);

    // 初始化完成
    IPS.updateText("System Ready");

    delay(700);
    // 初始化完成
    String statusText = String("Init Complete\nWiFi: ") +
                        (wifiProvision->isWiFiConnected() ? "Connected" : "None") +
                        ", BindCode: " +
                        (wifiProvision->getBindCode().length() > 0 ? "Yes" : "No");
    LOG_INFO("%s", statusText.c_str());
    IPS.updateText(statusText); // 屏幕显示最终状态
    delay(1000);
    IPS.initDisplay();
}


void loop() {
    // 1. 最高优先级：离线任务（无论是否配网，始终执行）
    DhtWeatherTimer_Loop(); // 温湿度采集
    IPS.Screen_Loop(); // 屏幕本地控制
    Keys_Scan(); // 按键扫描（检测用户主动操作）

    // 2. 配网/WiFi状态管理（不阻塞离线任务）
    wifiProvision->loop();

    // 3. 仅当WiFi连接且非配网时，执行联网任务
    if (wifiProvision->isWiFiConnected() && !wifiProvision->isProvisioningMode()) {
        BlinkerHandler_Loop(); // 联网：Blinker控制
        MqttLight_Loop(); // 联网：MQTT通信
    }
}
