/*
 * ESP32-C3 BLE 设备稳定版
 * 功能：解决：无限重启 + 编译错误 + 无法连接
 * 核心：移除易崩溃的底层广播API，用BLE库原生稳定接口
 */
#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// ===================== 硬件配置 =====================
#define LED_PIN       8    // LED连接GPIO8
#define LED_DELAY     500  // LED闪烁间隔(ms)
#define BAUD_RATE     115200 // 串口波特率

// ===================== BLE配置 =====================
#define BLE_DEVICE_NAME          "ESP32-C3-BLE"
#define BLE_SERVICE_UUID         "19B10000-E8F2-537E-4F6C-D104768A1214"
#define BLE_CHARACTERISTIC_UUID  "19B10001-E8F2-537E-4F6C-D104768A1214"

// ===================== 全局变量 =====================
BLEServer* pServer = NULL;
BLECharacteristic* pCharacteristic = NULL;
bool deviceConnected = false;
uint16_t connId = 0; // BLE连接ID

// ===================== BLE服务器回调 =====================
class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer, esp_ble_gatts_cb_param_t* param) {
        deviceConnected = true;
        connId = param->connect.conn_id;
        Serial.println("[BLE] ✅ 设备已连接");
        digitalWrite(LED_PIN, HIGH); // 连接成功LED常亮
    };

    void onDisconnect(BLEServer* pServer) {
        deviceConnected = false;
        Serial.println("[BLE] ❌ 手机已断开连接");

        // 安全断开连接（简化逻辑，避免崩溃）
        connId = 0;

        // 重启广播（仅用BLE库原生API）
        delay(300);
        BLEDevice::startAdvertising();
        Serial.println("[BLE] 🔄 广播已重新启动");
    }
};

// ===================== BLE特征值回调 =====================
class MyCharacteristicCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic* pCharacteristic) {
        std::string value = pCharacteristic->getValue();

        if (value.length() > 0) {
            Serial.print("[BLE] 收到数据: ");
            Serial.println(value.c_str());

            // LED控制逻辑
            if (value == "LED_ON") {
                digitalWrite(LED_PIN, HIGH);
                Serial.println("[LED] 已开启");
                pCharacteristic->setValue("LED已开启");
                pCharacteristic->notify();
            } else if (value == "LED_OFF") {
                digitalWrite(LED_PIN, LOW);
                Serial.println("[LED] 已关闭");
                pCharacteristic->setValue("LED已关闭");
                pCharacteristic->notify();
            }
        }
    }
};

void setup() {
    // 初始化串口（优先初始化，避免重启时日志丢失）
    Serial.begin(BAUD_RATE);
    delay(1000); // 给串口足够时间初始化
    Serial.println("\n====================================");
    Serial.println("ESP32-C3 BLE 设备稳定版启动");
    Serial.println("====================================");

    // 初始化LED（先于BLE，避免GPIO冲突）
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW); // 初始灭

    // ===================== BLE核心初始化（稳定版） =====================
    // 重置BLE状态（简化，避免栈崩溃）
    BLEDevice::init(BLE_DEVICE_NAME); // 仅初始化，不调用deinit（易触发重启）

    // 创建BLE服务器（延迟100ms，让BLE栈稳定）
    delay(100);
    pServer = BLEDevice::createServer();
    pServer->setCallbacks(new MyServerCallbacks());

    // 创建BLE服务（简化，避免UUID兼容问题）
    BLEService *pService = pServer->createService(BLE_SERVICE_UUID);

    // 创建BLE特征值（仅保留核心权限）
    pCharacteristic = pService->createCharacteristic(
        BLE_CHARACTERISTIC_UUID,
        BLECharacteristic::PROPERTY_READ |
        BLECharacteristic::PROPERTY_WRITE |
        BLECharacteristic::PROPERTY_NOTIFY
    );

    // 添加2902描述符（仅用BLE库原生API）
    pCharacteristic->addDescriptor(new BLE2902());
    pCharacteristic->setCallbacks(new MyCharacteristicCallbacks());
    pCharacteristic->setValue("ESP32-C3 Ready");

    // 启动服务（延迟50ms，让服务加载完成）
    delay(50);
    pService->start();

    // ===================== 广播配置（仅用BLE库稳定API） =====================
    BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
    // 仅保留核心配置，避免广播数据过长
    pAdvertising->addServiceUUID(BLE_SERVICE_UUID);
    pAdvertising->setScanResponse(true);
    pAdvertising->setMinPreferred(0x06);
    pAdvertising->setMaxPreferred(0x12);

    // 启动广播（延迟100ms，让广播配置生效）
    delay(100);
    BLEDevice::startAdvertising();

    // 打印初始化信息
    Serial.printf("[BLE] 设备名: %s\n", BLE_DEVICE_NAME);
    Serial.println("[BLE] 📡 广播已启动（稳定模式）");
    Serial.println("[系统] 等待设备连接...");
}

void loop() {
    // LED闪烁逻辑（简化，避免定时器冲突）
    static unsigned long previousMillis = 0;
    unsigned long currentMillis = millis();

    if (!deviceConnected && currentMillis - previousMillis >= LED_DELAY) {
        previousMillis = currentMillis;
        digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    }

    // USB串口数据转发（简化，避免缓冲区溢出）
    if (Serial.available() > 0) {
        String data = Serial.readStringUntil('\n');
        data.trim();
        if (data.length() > 0) {
            Serial.print("[USB] 收到数据: ");
            Serial.println(data);

            if (deviceConnected) {
                pCharacteristic->setValue(data.c_str());
                pCharacteristic->notify();
                Serial.println("[BLE] 数据已转发给设备");
            }
        }
    }

    delay(10); // 主循环延迟，避免CPU满载
}