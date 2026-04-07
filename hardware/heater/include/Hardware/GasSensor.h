#ifndef GASSENSOR_H
#define GASSENSOR_H

#include <Arduino.h>

// 默认传感器引脚定义（可在创建对象时覆盖）
#define DEFAULT_GAS_AO_PIN 19  // 默认模拟输出引脚（AO）
#define DEFAULT_GAS_DO_PIN 20  // 默认数字输出引脚（DO）

// ADC 配置（ESP32 专用）
#define ADC_RESOLUTION 4095  // 12位分辨率（0~4095）
#define REF_VOLTAGE 3.3      // ESP32 参考电压

// 烟雾检测配置
#define GAS_READ_INTERVAL 1000   // 读取间隔（1秒）
#define GAS_AO_THRESHOLD 0.9     // AO电压阈值（V）

// 烟雾检测事件类型
enum GasSensorEvent {
    GAS_EVENT_DETECTED,   // 检测到烟雾
    GAS_EVENT_CLEARED     // 烟雾已清除
};

// 回调函数类型定义
typedef void (*GasSensorCallback)(GasSensorEvent event, float voltage, bool isDetectedByDO);

/**
 * 烟雾传感器类
 * 实现非阻塞式烟雾检测，同时读取模拟电压和数字开关信号
 */
class GasSensor {
public:
    /**
     * 构造函数
     * @param aoPin 模拟输出引脚（AO）
     * @param doPin 数字输出引脚（DO）
     */
    GasSensor(uint8_t aoPin = DEFAULT_GAS_AO_PIN, uint8_t doPin = DEFAULT_GAS_DO_PIN);
    ~GasSensor();
    
    /**
     * 初始化烟雾传感器
     */
    void init();
    
    /**
     * 更新传感器状态（非阻塞）
     * 应在主循环中频繁调用
     */
    void loop();
    
    /**
     * 获取当前烟雾浓度电压值
     * @return 当前电压值（V）
     */
    float getVoltage();
    
    /**
     * 获取DO引脚状态
     * @return true表示检测到烟雾（低电平），false表示未检测到（高电平）
     */
    bool isDetectedByDO();
    
    /**
     * 获取综合检测结果
     * @return true表示检测到烟雾（AO或DO满足条件），false表示未检测到
     */
    bool isGasDetected();
    
    /**
     * 设置烟雾检测阈值
     * @param threshold AO电压阈值（V）
     */
    void setThreshold(float threshold);
    
    /**
     * 设置事件回调函数
     * @param callback 回调函数指针
     */
    void setCallback(GasSensorCallback callback);
    
    /**
     * 获取当前检测阈值
     * @return AO电压阈值（V）
     */
    float getThreshold();
    
    /**
     * 获取ADC原始值
     * @return ADC原始值（0-4095）
     */
    int getRawADCValue();
    
private:
    uint8_t _aoPin;          // 模拟输出引脚（AO）
    uint8_t _doPin;          // 数字输出引脚（DO）
    float _voltage;          // 当前电压值
    bool _isDetectedByDO;    // DO引脚检测状态
    bool _isGasDetected;     // 综合检测结果
    float _threshold;        // AO电压阈值
    unsigned long _lastReadTime;  // 上次读取时间
    int _rawADCValue;        // ADC原始值
    GasSensorCallback _callback;  // 回调函数
    bool _lastGasState;      // 上次烟雾状态（用于事件触发）
    
    /**
     * 读取传感器数据
     */
    void readSensor();
    
    /**
     * 触发事件回调
     * @param event 事件类型
     */
    void triggerCallback(GasSensorEvent event);
};

#endif // GASSENSOR_H