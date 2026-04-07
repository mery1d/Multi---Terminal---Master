#define LOG_MODULE_NAME "GAS"
#define LOG_MODULE_ENABLE LOG_MODULE_GAS
#define LOG_MODULE_DISABLE 1  // 修复：启用模块日志

#include <Arduino.h>
#include "../../include/Hardware/GasSensor.h"
#include "../../include/Log/LogUtil.h"

GasSensor::GasSensor(uint8_t aoPin, uint8_t doPin) {
    _aoPin = aoPin;
    _doPin = doPin;
    _voltage = 0.0;
    _isDetectedByDO = false;
    _isGasDetected = false;
    _threshold = GAS_AO_THRESHOLD;
    _lastReadTime = 0;
    _rawADCValue = 0;
    _callback = nullptr;
    _lastGasState = false;
}

GasSensor::~GasSensor() {
    // 析构函数，目前不需要特殊处理
}

void GasSensor::init() {
    // 初始化引脚
    pinMode(_aoPin, INPUT);
    pinMode(_doPin, INPUT_PULLUP);  // DO引脚设为输入，启用内部上拉电阻
    
    // 读取初始状态
    readSensor();
    
    // 记录初始状态
    _lastGasState = _isGasDetected;
    
    LOG_INFO("烟雾传感器初始化完成");
    LOG_DEBUG("AO引脚=%d, DO引脚=%d, 阈值=%.2fV", _aoPin, _doPin, _threshold);
}

void GasSensor::loop() {
    // 非阻塞式更新，只在达到读取间隔时才读取传感器数据
    unsigned long currentTime = millis();
    if (currentTime - _lastReadTime >= GAS_READ_INTERVAL) {
        _lastReadTime = currentTime;
        
        // 读取传感器数据
        readSensor();
        
        // 检查状态变化并触发事件
        if (_isGasDetected != _lastGasState) {
            GasSensorEvent event = _isGasDetected ? GAS_EVENT_DETECTED : GAS_EVENT_CLEARED;
            triggerCallback(event);
            _lastGasState = _isGasDetected;
        }
    }
}

float GasSensor::getVoltage() {
    return _voltage;
}

bool GasSensor::isDetectedByDO() {
    return _isDetectedByDO;
}

bool GasSensor::isGasDetected() {
    return _isGasDetected;
}

void GasSensor::setThreshold(float threshold) {
    _threshold = threshold;
    LOG_INFO("烟雾传感器阈值已更新为%.2fV", _threshold);
}

void GasSensor::setCallback(GasSensorCallback callback) {
    _callback = callback;
    LOG_INFO("烟雾传感器回调函数已设置");
}

float GasSensor::getThreshold() {
    return _threshold;
}

int GasSensor::getRawADCValue() {
    return _rawADCValue;
}

void GasSensor::readSensor() {
    // 1. 读取 AO 模拟值（浓度→电压）
    _rawADCValue = analogRead(_aoPin);
    _voltage = (float)_rawADCValue / ADC_RESOLUTION * REF_VOLTAGE;
    
    // 2. 读取 DO 数字值（开关信号）
    // 注意：传感器DO输出有效信号是「低电平」
    _isDetectedByDO = (digitalRead(_doPin) == LOW);
    
    // 3. 综合判断是否检测到烟雾
    // 条件：DO触发 或 AO电压超标
    _isGasDetected = (_isDetectedByDO || _voltage > _threshold);
    
    // 4. 记录日志
    LOG_INFO("AO: 原始值=%d | 电压=%.2fV | DO: %s | 综合检测: %s",
            _rawADCValue, _voltage,
            _isDetectedByDO ? "检测到气体（低电平）" : "无气体（高电平）",
            _isGasDetected ? "检测到烟雾" : "未检测到烟雾");
    
    // 5. 如果检测到烟雾，记录警告日志
    if (_isGasDetected) {
        LOG_WARN("烟雾浓度超标！AO=%.2fV, DO=%s", 
                _voltage, _isDetectedByDO ? "触发" : "未触发");
    }
}

void GasSensor::triggerCallback(GasSensorEvent event) {
    if (_callback != nullptr) {
        _callback(event, _voltage, _isDetectedByDO);
    }
}