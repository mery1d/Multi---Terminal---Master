#ifndef WINDMILL_LIGHT_H
#define WINDMILL_LIGHT_H

#include <EEPROM.h>
#include "Hardware/Core/L298N.h"

// EEPROM存储地址定义
#define EEPROM_MAX_RUNTIME_ADDR 0x00
#define EEPROM_MAGIC_NUMBER_ADDR 0x01
#define EEPROM_MAGIC_NUMBER 0xA5

/**
 * 风车灯控制类
 * 控制风车和灯的开关和亮度/转速
 * 使用L298N电机驱动库
 */
class WindmillLight {
public:
    /**
     * 构造函数
     * @param windmillIn1 风车电机IN1引脚
     * @param windmillIn2 风车电机IN2引脚
     * @param lightIn3 灯电机IN3引脚
     * @param lightIn4 灯电机IN4引脚
     */
    WindmillLight(int windmillIn1 = 8, int windmillIn2 = 6, int lightIn3 = 2, int lightIn4 = 10);

    /**
     * 初始化风车灯
     */
    void init();

    /**
     * 一起打开风车和灯
     */
    void turnAllOn();

    /**
     * 一起关闭风车和灯
     */
    void turnAllOff();

    /**
     * 单独打开风车
     */
    void turnWindmillOn();

    /**
     * 单独关闭风车
     */
    void turnWindmillOff();

    /**
     * 单独打开灯
     */
    void turnLightOn();

    /**
     * 单独关闭灯
     */
    void turnLightOff();

    /**
     * 设置风车转速
     * @param speed 转速值（0-100，对应PWM值）
     */
    void setWindmillSpeed(int speed);

    /**
     * 设置灯亮度
     * @param brightness 亮度值（0-100，对应PWM值）
     */
    void setLightBrightness(int brightness);

    /**
     * 获取当前风车状态
     * @return true表示打开，false表示关闭
     */
    bool isWindmillOn() const;

    /**
     * 获取当前灯状态
     * @return true表示打开，false表示关闭
     */
    bool isLightOn() const;

    /**
     * 获取当前风车转速
     * @return 转速值（0-100，对应PWM值）
     */
    int getWindmillSpeed() const;

    /**
     * 获取当前灯亮度
     * @return 亮度值（0-100，对应PWM值）
     */
    int getLightBrightness() const;

    /**
     * 设置最大运行时间
     * @param minutes 最大运行时间（分钟）
     */
    void setMaxRunTime(int minutes);

    /**
     * 获取最大运行时间
     * @return 最大运行时间（分钟）
     */
    int getMaxRunTime() const;

    /**
     * 重置运行时间计时器
     */
    void resetRunTime();

    /**
     * 检查是否已达到最大运行时间
     * @return true表示已超时，false表示未超时
     */
    bool checkRunTimeTimeout();

    /**
     * 设置是否已超时
     * @param timedOut true表示已超时，false表示未超时
     */
    void setTimedOut(bool timedOut);

    /**
     * 检查是否已超时
     * @return true表示已超时，false表示未超时
     */
    bool isTimedOut() const;

private:
    L298N windmill_;    // 风车电机
    L298N light_;       // 灯电机
    bool windmillOn_;    // 风车开关状态
    bool lightOn_;       // 灯开关状态
    bool windmillClockwise_; // 风车旋转方向，true表示顺时针，false表示逆时针
    int windmillSpeed_;  // 风车转速（0-100，对应PWM值）
    int lightBrightness_;// 灯亮度（0-100，对应PWM值）
    int maxRunTime_;     // 最大运行时间（分钟）
    unsigned long runStartTime_; // 运行开始时间（毫秒）
    bool timedOut_;      // 是否已超时

public:
    /**
     * 切换风车旋转方向
     */
    void toggleWindmillDirection();
    
    /**
     * 设置风车旋转方向
     * @param clockwise true表示顺时针，false表示逆时针
     */
    void setWindmillDirection(bool clockwise);
    
    /**
     * 获取当前风车旋转方向
     * @return true表示顺时针，false表示逆时针
     */
    bool getWindmillDirection() const;

private:
    /**
     * 将0-100的值转换为0-255的PWM值
     * @param percent 百分比值（0-100）
     * @param isMotor 是否为电机（true为电机，false为灯）
     */
    int percentToPwm(int percent, bool isMotor) const;
};

#endif // WINDMILL_LIGHT_H
