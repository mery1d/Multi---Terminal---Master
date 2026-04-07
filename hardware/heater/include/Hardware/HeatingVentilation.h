#ifndef HEATING_VENTILATION_H
#define HEATING_VENTILATION_H

#include <stdint.h>
#include <Arduino.h>

// 引脚定义
#define HEATING_PIN 47    // 加热丝引脚
#define VENTILATION_PIN 48 // 风机引脚

// 加热通风模块事件类型
typedef enum {
    HVAC_EVENT_POWER_ON,     // 整体开机
    HVAC_EVENT_POWER_OFF,    // 整体关机
    HVAC_EVENT_HEATER_ON,    // 加热丝开启
    HVAC_EVENT_HEATER_OFF,   // 加热丝关闭
    HVAC_EVENT_FAN_ON,       // 风机开启
    HVAC_EVENT_FAN_OFF,      // 风机关闭
    HVAC_EVENT_TEMPERATURE_CHANGED, // 温度档位变化
    HVAC_EVENT_FAN_SPEED_CHANGED    // 风速档位变化
} HvacEvent;

// 回调函数类型
typedef void (*HvacCallback)(HvacEvent event, uint8_t temperature, uint8_t fanSpeed, bool isHeaterOn, bool isFanOn);

class HeatingVentilation {
private:
    uint8_t _heatingPin;     // 加热丝引脚
    uint8_t _ventilationPin; // 风机引脚
    uint8_t _temperature;    // 温度档位（0-100）
    uint8_t _fanSpeed;       // 风机速度档位（0-100）
    bool _isPowerOn;         // 整体电源状态
    bool _isHeaterOn;        // 加热丝状态
    bool _isFanOn;           // 风机状态
    HvacCallback _callback;  // 事件回调函数

    // PWM通道配置
    static const int HEATER_CHANNEL = 0;
    static const int FAN_CHANNEL = 1;
    static const int PWM_FREQ = 1000;
    static const int PWM_RESOLUTION = 8;

    void updateHeaterOutput();
    void updateFanOutput();
    void notifyCallback(HvacEvent event);

public:
    /**
     * @brief 构造函数
     * @param heatingPin 加热丝引脚
     * @param ventilationPin 风机引脚
     */
    HeatingVentilation(uint8_t heatingPin = HEATING_PIN, uint8_t ventilationPin = VENTILATION_PIN);

    /**
     * @brief 析构函数
     */
    ~HeatingVentilation();

    /**
     * @brief 初始化模块
     */
    void init();

    /**
     * @brief 设置事件回调函数
     * @param callback 回调函数指针
     */
    void setCallback(HvacCallback callback);

    /**
     * @brief 整体电源控制
     * @param on true开启，false关闭
     */
    void setPower(bool on);

    /**
     * @brief 获取整体电源状态
     * @return true开启，false关闭
     */
    bool isPowerOn() const;

    /**
     * @brief 加热丝控制
     * @param on true开启，false关闭
     */
    void setHeater(bool on);

    /**
     * @brief 获取加热丝状态
     * @return true开启，false关闭
     */
    bool isHeaterOn() const;

    /**
     * @brief 风机控制
     * @param on true开启，false关闭
     */
    void setFan(bool on);

    /**
     * @brief 获取风机状态
     * @return true开启，false关闭
     */
    bool isFanOn() const;

    /**
     * @brief 设置温度档位
     * @param level 温度档位（0-100）
     */
    void setTemperature(uint8_t level);

    /**
     * @brief 获取温度档位
     * @return 温度档位（0-100）
     */
    uint8_t getTemperature() const;

    /**
     * @brief 设置风机速度档位
     * @param level 风速档位（0-100）
     */
    void setFanSpeed(uint8_t level);

    /**
     * @brief 获取风机速度档位
     * @return 风速档位（0-100）
     */
    uint8_t getFanSpeed() const;

    /**
     * @brief 整体增加档位（温度和风速同时增加）
     * @param delta 增加量
     */
    void increaseOverall(uint8_t delta = 10);

    /**
     * @brief 整体减少档位（温度和风速同时减少）
     * @param delta 减少量
     */
    void decreaseOverall(uint8_t delta = 10);

    /**
     * @brief 增加温度档位
     * @param delta 增加量
     */
    void increaseTemperature(uint8_t delta = 10);

    /**
     * @brief 减少温度档位
     * @param delta 减少量
     */
    void decreaseTemperature(uint8_t delta = 10);

    /**
     * @brief 增加风机速度档位
     * @param delta 增加量
     */
    void increaseFanSpeed(uint8_t delta = 10);

    /**
     * @brief 减少风机速度档位
     * @param delta 减少量
     */
    void decreaseFanSpeed(uint8_t delta = 10);

    /**
     * @brief 同时设置温度和风速档位
     * @param temperature 温度档位（0-100）
     * @param fanSpeed 风速档位（0-100）
     */
    void setBothLevels(uint8_t temperature, uint8_t fanSpeed);
};

#endif // HEATING_VENTILATION_H
