#ifndef SMART_TEMPERATURE_CONTROLLER_H
#define SMART_TEMPERATURE_CONTROLLER_H

#include <stdint.h>
#include <Arduino.h>
#include "HeatingVentilation.h"
#include "DHT11Sensor.h"

// 智能温度控制模式
typedef enum {
    SMART_MODE_ECO = 1,      // 节能模式
    SMART_MODE_SLEEP = 2,    // 睡眠模式  
    SMART_MODE_HEAT = 3,     // 制热模式
    SMART_MODE_AUTO = 4      // 自动模式
} SmartTemperatureMode;

// 控制事件类型
typedef enum {
    SMART_EVENT_MODE_CHANGED,      // 模式改变
    SMART_EVENT_POWER_ON,          // 电源开启
    SMART_EVENT_POWER_OFF,         // 电源关闭
    SMART_EVENT_TARGET_REACHED,    // 达到目标温度
    SMART_EVENT_OVERHEAT_WARNING,  // 过热警告
    SMART_EVENT_SENSOR_ERROR       // 传感器错误
} SmartTemperatureEvent;

// 控制回调函数类型
typedef void (*SmartTemperatureCallback)(SmartTemperatureEvent event, int currentTemp, int targetTemp, bool isHeating, bool isFanOn);

class SmartTemperatureController {
private:
    HeatingVentilation* _hvac;      // 加热通风模块指针
    DHT11Sensor* _environmentSensor; // 环境温湿度传感器
    DHT11Sensor* _stoveSensor;      // 炉子温湿度传感器
    
    SmartTemperatureMode _currentMode; // 当前工作模式
    int _targetTemperature;           // 目标温度
    bool _isPowerOn;                  // 电源状态
    bool _isAutoControl;              // 是否启用自动控制
    
    // 模式预设温度（摄氏度）
    const uint8_t ECO_TEMP = 22;      // ECO模式：22°C（舒适节能）
    const uint8_t SLEEP_TEMP = 18;    // SLEEP模式：18°C（睡眠温度）
    const uint8_t HEAT_TEMP = 25;     // HEAT模式：25°C（制热模式）
    const uint8_t AUTO_TEMP = 20;     // AUTO模式：20°C（自动默认）
    
    // 控制参数
    const int TEMPERATURE_HYSTERESIS = 1; // 温度滞后范围（±1°C）
    const unsigned long CONTROL_INTERVAL = 10000; // 控制间隔（10秒）
    const int MIN_SAFE_TEMP = 15;       // 最小安全温度
    const int MAX_SAFE_TEMP = 30;       // 最大安全温度
    
    // 状态跟踪
    unsigned long _lastControlTime;     // 上次控制时间
    bool _isHeating;                    // 是否正在加热
    bool _targetReached;                // 是否达到目标温度
    SmartTemperatureCallback _callback; // 事件回调函数
    
    // 内部方法
    void performAutoControl();
    void updateHeatingState();
    void checkTemperatureSafety();
    void notifyCallback(SmartTemperatureEvent event);
    bool isTemperatureValid(float temp);

public:
    /**
     * @brief 构造函数
     * @param hvac 加热通风模块指针
     * @param environmentSensor 环境温湿度传感器指针
     * @param stoveSensor 炉子温湿度传感器指针
     */
    SmartTemperatureController(HeatingVentilation* hvac, 
                              DHT11Sensor* environmentSensor, 
                              DHT11Sensor* stoveSensor);
    
    /**
     * @brief 析构函数
     */
    ~SmartTemperatureController();
    
    /**
     * @brief 初始化智能温度控制器
     */
    void init();
    
    /**
     * @brief 设置事件回调函数
     * @param callback 回调函数指针
     */
    void setCallback(SmartTemperatureCallback callback);
    
    /**
     * @brief 设置工作模式
     * @param mode 工作模式
     */
    void setMode(SmartTemperatureMode mode);
    
    /**
     * @brief 获取当前工作模式
     * @return 当前模式
     */
    SmartTemperatureMode getMode() const;
    
    /**
     * @brief 获取当前工作模式（别名）
     * @return 当前模式
     */
    SmartTemperatureMode getCurrentMode() const;
    
    /**
     * @brief 设置目标温度
     * @param temperature 目标温度（15-30°C）
     */
    void setTargetTemperature(int temperature);
    
    /**
     * @brief 获取目标温度
     * @return 目标温度
     */
    int getTargetTemperature() const;
    
    /**
     * @brief 电源控制
     * @param on true开启，false关闭
     */
    void setPower(bool on);
    
    /**
     * @brief 获取电源状态
     * @return true开启，false关闭
     */
    bool isPowerOn() const;
    
    /**
     * @brief 开启电源
     */
    void powerOn();
    
    /**
     * @brief 关闭电源
     */
    void powerOff();
    
    /**
     * @brief 设置自动控制模式
     * @param autoMode true启用自动控制，false手动控制
     */
    void setAutoControl(bool autoMode);
    
    /**
     * @brief 获取自动控制状态
     * @return 是否启用自动控制
     */
    bool isAutoControlEnabled() const;
    
    /**
     * @brief 手动增加温度档位
     * @param delta 增加量（默认1°C）
     */
    void increaseTemperature(uint8_t delta = 1);
    
    /**
     * @brief 手动减少温度档位
     * @param delta 减少量（默认1°C）
     */
    void decreaseTemperature(uint8_t delta = 1);
    
    /**
     * @brief 调整目标温度（增加或减少）
     * @param delta 调整量（正数增加，负数减少）
     */
    void adjustTargetTemperature(int delta);
    
    /**
     * @brief 重置为默认设置
     */
    void resetToDefaults();
    
    /**
     * @brief 手动开启加热
     */
    void manualHeatingOn();
    
    /**
     * @brief 手动关闭加热
     */
    void manualHeatingOff();
    
    /**
     * @brief 手动开启风机
     */
    void manualFanOn();
    
    /**
     * @brief 手动关闭风机
     */
    void manualFanOff();
    
    /**
     * @brief 执行控制循环（需要在主循环中调用）
     */
    void loop();
    
    /**
     * @brief 获取环境温度（优先使用环境传感器）
     * @return 环境温度，无效时返回-1
     */
    int getEnvironmentTemperature() const;
    
    /**
     * @brief 获取炉子温度（优先使用炉子传感器）
     * @return 炉子温度，无效时返回-1
     */
    int getStoveTemperature() const;
    
    /**
     * @brief 获取平均温度（综合两个传感器）
     * @return 平均温度，两个传感器都无效时返回-1
     */
    int getAverageTemperature() const;
    
    /**
     * @brief 获取环境湿度
     * @return 环境湿度，无效时返回-1.0
     */
    float getEnvironmentHumidity() const;
    
    /**
     * @brief 获取炉子湿度
     * @return 炉子湿度，无效时返回-1.0
     */
    float getStoveHumidity() const;
    
    /**
     * @brief 获取平均湿度（综合两个传感器）
     * @return 平均湿度，两个传感器都无效时返回-1.0
     */
    float getAverageHumidity() const;
    
    /**
     * @brief 获取温度差值（环境-炉子）
     * @return 温度差值，负值表示炉子比环境热
     */
    int getTemperatureDifference() const;
    
    /**
     * @brief 检查传感器健康状态
     * @return 传感器状态字符串
     */
    String getSensorStatus() const;
    
    /**
     * @brief 检查是否正在加热
     * @return 是否正在加热
     */
    bool isHeating() const;
    
    /**
     * @brief 检查是否达到目标温度
     * @return 是否达到目标
     */
    bool isTargetReached() const;
    
    /**
     * @brief 紧急停止加热
     */
    void emergencyStop();
    
    /**
     * @brief 获取模块状态信息
     * @return 状态信息字符串
     */
    String getStatusInfo() const;
};

#endif // SMART_TEMPERATURE_CONTROLLER_H