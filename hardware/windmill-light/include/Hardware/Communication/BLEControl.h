#ifndef BLE_CONTROL_H
#define BLE_CONTROL_H

#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <vector>
#include <esp_bt_main.h>
#include <esp_bt.h>
#include <esp_gap_bt_api.h>
#include "Hardware/Core/WindmillLight.h"
#include "Hardware/Communication/APControl.h"

/**
 * BLE控制类
 * 实现蓝牙通信功能，处理App与设备之间的双向通信
 */
class BLEControl {
public:
    /**
     * 构造函数
     * @param windmillLight 风车灯对象引用
     */
    explicit BLEControl(WindmillLight& windmillLight);
    
    /**
     * 析构函数
     */
    ~BLEControl();
    
    /**
     * 初始化BLE
     */
    void init();
    
    /**
     * 检查BLE连接状态
     * @return true表示已连接，false表示未连接
     */
    bool isConnected() const;
    
    /**
     * 设置AP控制对象
     * @param apControl AP控制对象指针
     */
    void setAPControl(APControl* apControl);
    
    /**
     * 发送状态更新
     */
    void sendStatusUpdate();
    
private:
    WindmillLight& windmillLight_;  // 风车灯对象引用
    APControl* apControl_;          // AP控制对象指针
    BLEServer* pServer_;           // BLE服务器对象
    BLECharacteristic* pCharacteristic_;  // BLE特征值对象
    bool deviceConnected_;         // 设备连接状态
    
    // BLE服务器回调类
    class MyServerCallbacks : public BLEServerCallbacks {
    public:
        MyServerCallbacks(BLEControl& bleControl) : bleControl_(bleControl) {}
        void onConnect(BLEServer* pServer, esp_ble_gatts_cb_param_t* param) override;
        void onDisconnect(BLEServer* pServer) override;
    private:
        BLEControl& bleControl_;
    };
    
    // BLE特征值回调类
    class MyCharacteristicCallbacks : public BLECharacteristicCallbacks {
    public:
        MyCharacteristicCallbacks(BLEControl& bleControl) : bleControl_(bleControl) {}
        void onWrite(BLECharacteristic* pCharacteristic) override;
    private:
        BLEControl& bleControl_;
    };
    
    // 解析JSON命令
    void parseCommand(const std::string& command);
    
    // 构建状态JSON
    String buildStatusJson();
    
    // 编码状态为二进制数据
    std::vector<uint8_t> encodeStatus();
    
    // 发送二进制状态
    void sendBinaryStatus();
};

#endif // BLE_CONTROL_H
