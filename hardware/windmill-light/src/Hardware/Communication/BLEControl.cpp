// 模块日志配置
#define LOG_MODULE_NAME "BLE_CONTROL"
#include "Hardware/Communication/BLEControl.h"
#include "Hardware/Communication/APControl.h"
#include "Hardware/Core/WindmillLight.h"
#include "Log/LogUtil.h"
#include <ArduinoJson.h>

// BLE配置
#define BLE_DEVICE_NAME          "WindmillLight"
#define BLE_SERVICE_UUID         "19B10000-E8F2-537E-4F6C-D104768A1214"
#define BLE_CHARACTERISTIC_UUID  "19B10001-E8F2-537E-4F6C-D104768A1214"

/**
 * 构造函数
 */
BLEControl::BLEControl(WindmillLight& windmillLight) : 
    windmillLight_(windmillLight),
    apControl_(nullptr),
    pServer_(nullptr),
    pCharacteristic_(nullptr),
    deviceConnected_(false) {
}

/**
 * 设置AP控制对象
 */
void BLEControl::setAPControl(APControl* apControl) {
    apControl_ = apControl;
    LOG_INFO("AP控制对象已设置");
}

/**
 * 析构函数
 */
BLEControl::~BLEControl() {
    BLEDevice::deinit();
}

/**
 * 初始化BLE
 */
void BLEControl::init() {
    LOG_INFO("初始化BLE控制...");
    
    // 初始化BLE设备
    BLEDevice::init(BLE_DEVICE_NAME);
    
    // 创建BLE服务器
    pServer_ = BLEDevice::createServer();
    pServer_->setCallbacks(new MyServerCallbacks(*this));
    
    // 创建BLE服务
    BLEService* pService = pServer_->createService(BLE_SERVICE_UUID);
    
    // 创建BLE特征值
    pCharacteristic_ = pService->createCharacteristic(
        BLE_CHARACTERISTIC_UUID,
        BLECharacteristic::PROPERTY_READ |
        BLECharacteristic::PROPERTY_WRITE |
        BLECharacteristic::PROPERTY_NOTIFY
    );
    
    // 添加2902描述符
    pCharacteristic_->addDescriptor(new BLE2902());
    pCharacteristic_->setCallbacks(new MyCharacteristicCallbacks(*this));
    
    // 设置初始值
    String initialStatus = buildStatusJson();
    pCharacteristic_->setValue(initialStatus.c_str());
    
    // MTU设置暂时注释掉
    // esp_ble_gatt_set_local_mtu(517);
    
    // 启动服务
    pService->start();
    
    // 配置广播
    BLEAdvertising* pAdvertising = BLEDevice::getAdvertising();
    pAdvertising->addServiceUUID(BLE_SERVICE_UUID);
    pAdvertising->setScanResponse(true);
    pAdvertising->setMinPreferred(0x06);
    pAdvertising->setMaxPreferred(0x12);
    
    // 启动广播
    BLEDevice::startAdvertising();
    
    LOG_INFO("BLE初始化完成，设备名称: %s", BLE_DEVICE_NAME);
    LOG_INFO("广播已启动，等待设备连接...");
}

/**
 * 检查BLE连接状态
 */
bool BLEControl::isConnected() const {
    return deviceConnected_;
}

/**
 * 编码状态为二进制数据
 */
std::vector<uint8_t> BLEControl::encodeStatus() {
    std::vector<uint8_t> data(8, 0);
    
    // 编码布尔状态（字节0）
    if (windmillLight_.isWindmillOn()) data[0] |= (1 << 4);
    if (windmillLight_.isLightOn()) data[0] |= (1 << 5);
    if (windmillLight_.getWindmillDirection()) data[0] |= (1 << 6);
    
    // 编码风车转速（字节1）
    data[1] = windmillLight_.getWindmillSpeed();
    
    // 编码灯光亮度（字节2）
    data[2] = windmillLight_.getLightBrightness();
    
    // 编码最大运行时间（字节3-4，大端序）
    uint16_t maxRunTime = windmillLight_.getMaxRunTime();
    data[3] = (maxRunTime >> 8) & 0xFF;
    data[4] = maxRunTime & 0xFF;
    
    // 编码AP模式状态（字节5）
    if (apControl_ && apControl_->isRunning()) data[5] = 1;
    else data[5] = 0;
    
    // 计算校验和（字节7）
    uint8_t checksum = 0;
    for (int i = 0; i < 7; i++) {
        checksum ^= data[i];
    }
    data[7] = checksum;
    
    return data;
}

/**
 * 发送二进制状态
 */
void BLEControl::sendBinaryStatus() {
    if (!deviceConnected_ || !pCharacteristic_) {
        return;
    }
    
    std::vector<uint8_t> statusData = encodeStatus();
    pCharacteristic_->setValue(statusData.data(), statusData.size());
    pCharacteristic_->notify();
    
    LOG_INFO("发送二进制状态更新");
}

/**
 * 发送状态更新
 */
void BLEControl::sendStatusUpdate() {
    if (!deviceConnected_ || !pCharacteristic_) {
        return;
    }
    
    // 发送二进制状态更新
    sendBinaryStatus();
    
    // 保留JSON格式作为备份
    // String statusJson = buildStatusJson();
    // pCharacteristic_->setValue(statusJson.c_str());
    // pCharacteristic_->notify();
    // 
    // LOG_INFO("发送状态更新: %s", statusJson.c_str());
}

/**
 * 构建状态JSON
 */
String BLEControl::buildStatusJson() {
    DynamicJsonDocument doc(256);
    doc["cmd"] = "status";
    
    JsonObject data = doc.createNestedObject("data");
    data["windmillOn"] = windmillLight_.isWindmillOn();
    data["lightOn"] = windmillLight_.isLightOn();
    data["windmillSpeed"] = windmillLight_.getWindmillSpeed();
    data["lightBrightness"] = windmillLight_.getLightBrightness();
    data["windmillDirection"] = windmillLight_.getWindmillDirection();
    data["maxRunTime"] = windmillLight_.getMaxRunTime();
    data["apMode"] = apControl_ ? apControl_->isRunning() : false;
    
    String jsonString;
    serializeJson(doc, jsonString);
    return jsonString;
}

/**
 * 解析JSON命令
 */
void BLEControl::parseCommand(const std::string& command) {
    LOG_INFO("收到命令: %s", command.c_str());
    
    DynamicJsonDocument doc(256);
    DeserializationError error = deserializeJson(doc, command);
    
    if (error) {
        LOG_ERROR("JSON解析错误: %s", error.c_str());
        return;
    }
    
    // 支持简化格式：cmd -> c, target -> t, action -> a, value -> v
    String cmd = doc.containsKey("c") ? doc["c"] : doc["cmd"];
    
    if (cmd == "control" || cmd == "c") {
        String target = doc.containsKey("t") ? doc["t"] : doc["target"];
        String action = doc.containsKey("a") ? doc["a"] : doc["action"];
        
        if (target == "windmill" || target == "w") {
            if (action == "on" || action == "o") {
                windmillLight_.turnWindmillOn();
            } else if (action == "off" || action == "f") {
                windmillLight_.turnWindmillOff();
            } else if (action == "setSpeed" || action == "s") {
                int speed = doc.containsKey("v") ? doc["v"] : doc["value"];
                windmillLight_.setWindmillSpeed(speed);
            } else if (action == "setDirection" || action == "d") {
                bool direction = doc.containsKey("v") ? doc["v"] : doc["value"];
                windmillLight_.setWindmillDirection(direction);
            }
        } else if (target == "light" || target == "l") {
            if (action == "on" || action == "o") {
                windmillLight_.turnLightOn();
            } else if (action == "off" || action == "f") {
                windmillLight_.turnLightOff();
            } else if (action == "setBrightness" || action == "b") {
                int brightness = doc.containsKey("v") ? doc["v"] : doc["value"];
                windmillLight_.setLightBrightness(brightness);
            }
        } else if (target == "all" || target == "a") {
            if (action == "on" || action == "o") {
                windmillLight_.turnAllOn();
            } else if (action == "off" || action == "f") {
                windmillLight_.turnAllOff();
            } else if (action == "setRunTime" || action == "r") {
                int runTime = doc.containsKey("v") ? doc["v"] : doc["value"];
                windmillLight_.setMaxRunTime(runTime);
            }
        } else if (target == "ap" || target == "p") {
            if (action == "on" || action == "o") {
                if (apControl_) {
                    apControl_->start("WindmillLight", "12345678", 0);
                    LOG_INFO("BLE命令：打开AP模式");
                } else {
                    LOG_ERROR("AP控制对象未设置");
                }
            } else if (action == "off" || action == "f") {
                if (apControl_) {
                    apControl_->stop();
                    LOG_INFO("BLE命令：关闭AP模式");
                } else {
                    LOG_ERROR("AP控制对象未设置");
                }
            }
        }
        
        // 发送状态更新
        sendStatusUpdate();
        
    } else if (cmd == "status" || cmd == "s") {
        // 发送状态更新
        sendStatusUpdate();
    }
}

/**
 * BLE服务器回调 - 连接事件
 */
void BLEControl::MyServerCallbacks::onConnect(BLEServer* pServer, esp_ble_gatts_cb_param_t* param) {
    bleControl_.deviceConnected_ = true;
    LOG_INFO("设备已连接");
    
    // 发送初始状态
    bleControl_.sendStatusUpdate();
}

/**
 * BLE服务器回调 - 断开连接事件
 */
void BLEControl::MyServerCallbacks::onDisconnect(BLEServer* pServer) {
    bleControl_.deviceConnected_ = false;
    LOG_INFO("设备已断开连接");
    
    // 重启广播
    delay(300);
    BLEDevice::startAdvertising();
    LOG_INFO("广播已重新启动");
}

/**
 * BLE特征值回调 - 写入事件
 */
void BLEControl::MyCharacteristicCallbacks::onWrite(BLECharacteristic* pCharacteristic) {
    std::string value = pCharacteristic->getValue();
    
    if (value.length() > 0) {
        bleControl_.parseCommand(value);
    }
}
