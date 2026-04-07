// 风车灯模块日志配置
#define LOG_MODULE_NAME "WINDMILL_LIGHT"
#include <Arduino.h>
#include "Hardware/Core/WindmillLight.h"
#include "Hardware/Core/L298N.h"
#include "Log/LogUtil.h"
#include <EEPROM.h>

// 取消重复的LOG_MODULE_DISABLE定义

/**
 * 构造函数
 */
WindmillLight::WindmillLight(int windmillIn1, int windmillIn2, int lightIn3, int lightIn4) :
    windmill_(windmillIn1, windmillIn2, 0, 1),
    light_(lightIn3, lightIn4, 2, 3),
    windmillOn_(false),
    lightOn_(false),
    windmillClockwise_(true), // 初始方向为顺时针
    windmillSpeed_(50),  // 初始转速，50（对应中间值）
    lightBrightness_(50),  // 初始亮度，50（对应中间值）
    maxRunTime_(60), // 默认最大运行时间1小时
    runStartTime_(0),
    timedOut_(false) {
}

/**
 * 初始化风车灯
 */
void WindmillLight::init() {
    // 初始化L298N电机驱动
    windmill_.begin(20000, 8);  // 20kHz频率，8位分辨率
    light_.begin(20000, 8);     // 20kHz频率，8位分辨率
    
    // 初始化EEPROM
    EEPROM.begin(512);
    
    // 检查EEPROM中是否有保存的数据
    byte magicNumber = EEPROM.read(EEPROM_MAGIC_NUMBER_ADDR);
    if (magicNumber == EEPROM_MAGIC_NUMBER) {
        // 读取保存的最大运行时间
        maxRunTime_ = EEPROM.read(EEPROM_MAX_RUNTIME_ADDR);
        LOG_INFO("从EEPROM读取到最大运行时间: %d分钟", maxRunTime_);
    } else {
        // 第一次使用，写入默认值
        EEPROM.write(EEPROM_MAX_RUNTIME_ADDR, maxRunTime_);
        EEPROM.write(EEPROM_MAGIC_NUMBER_ADDR, EEPROM_MAGIC_NUMBER);
        EEPROM.commit();
        LOG_INFO("EEPROM初始化完成，写入默认最大运行时间: %d分钟", maxRunTime_);
    }
    
    LOG_INFO("风车灯初始化完成");
}

/**
 * 一起打开风车和灯
 */
void WindmillLight::turnAllOn() {
    windmillOn_ = true;
    lightOn_ = true;
    
    // 如果当前转速为0，自动设置为1档位
    if (windmillSpeed_ == 0) {
        windmillSpeed_ = 1;
        LOG_INFO("风车转速为0，自动设置为1档位");
    }
    
    // 如果当前亮度为0，自动设置为1档位
    if (lightBrightness_ == 0) {
        lightBrightness_ = 1;
        LOG_INFO("灯亮度为0，自动设置为1档位");
    }
    
    // 启动脉冲技术：先使用较高PWM值启动电机
    int windmillPwm = percentToPwm(windmillSpeed_, true);
    if (windmillPwm < 150) {  // 如果目标PWM值较低，需要启动脉冲
        windmill_.forward(180);  // 使用较高PWM值启动
        delay(50);  // 延迟50ms让电机启动
    }
    
    // 应用当前转速和亮度
    windmill_.forward(windmillPwm);
    light_.forward(percentToPwm(lightBrightness_, false)); // 使用正转控制灯
    
    // 重置运行时间
    resetRunTime();
    
    LOG_INFO("风车和灯已一起打开，风车转速: %d档位，灯亮度: %d档位", windmillSpeed_, lightBrightness_);
}

/**
 * 一起关闭风车和灯
 */
void WindmillLight::turnAllOff() {
    windmillOn_ = false;
    lightOn_ = false;
    
    windmill_.stop();
    light_.stop();
    
    LOG_INFO("风车和灯已一起关闭");
}

/**
 * 单独打开风车
 */
void WindmillLight::turnWindmillOn() {
    windmillOn_ = true;
    
    // 如果当前转速为0，自动设置为1
    if (windmillSpeed_ == 0) {
        windmillSpeed_ = 1;
        LOG_INFO("风车转速为0，自动设置为1");
    }
    
    // 启动脉冲技术：先使用较高PWM值启动电机
    int targetPwm = percentToPwm(windmillSpeed_, true);
    if (targetPwm < 150) {  // 如果目标PWM值较低，需要启动脉冲
        if (windmillClockwise_) {
            windmill_.forward(180);  // 使用较高PWM值启动
        } else {
            windmill_.reverse(180);  // 使用较高PWM值启动
        }
        delay(50);  // 延迟50ms让电机启动
    }
    
    // 然后设置目标转速和方向
    if (windmillClockwise_) {
        windmill_.forward(targetPwm);
    } else {
        windmill_.reverse(targetPwm);
    }
    
    // 重置运行时间
    resetRunTime();
    
    LOG_INFO("风车已单独打开，转速: %d，方向: %s", windmillSpeed_, windmillClockwise_ ? "顺时针" : "逆时针");
}

/**
 * 单独关闭风车
 */
void WindmillLight::turnWindmillOff() {
    windmillOn_ = false;
    windmill_.stop();
    LOG_INFO("风车已单独关闭");
}

/**
 * 单独打开灯
 */
void WindmillLight::turnLightOn() {
    lightOn_ = true;
    
    // 如果当前亮度为0，自动设置为1档位
    if (lightBrightness_ == 0) {
        lightBrightness_ = 1;
        LOG_INFO("灯亮度为0，自动设置为1档位");
    }
    
    light_.forward(percentToPwm(lightBrightness_, false)); // 使用正转控制灯
    
    // 重置运行时间
    resetRunTime();
    
    LOG_INFO("灯已单独打开，亮度: %d档位", lightBrightness_);
}

/**
 * 单独关闭灯
 */
void WindmillLight::turnLightOff() {
    lightOn_ = false;
    light_.stop();
    LOG_INFO("灯已单独关闭");
}

/**
 * 设置风车转速
 * @param speed 转速值（0-100，对应PWM值）
 */
void WindmillLight::setWindmillSpeed(int speed) {
    // 限制转速范围在0-100
    windmillSpeed_ = constrain(speed, 0, 100);
    
    // 如果风车是打开状态，应用新转速
    if (windmillOn_) {
        int targetPwm = percentToPwm(windmillSpeed_, true);
        if (targetPwm > 0) {
            if (windmillClockwise_) {
                windmill_.forward(targetPwm);
            } else {
                windmill_.reverse(targetPwm);
            }
        } else {
            windmill_.stop();
            windmillOn_ = false;
        }
    }
    
    // 重置运行时间
    resetRunTime();
    
    LOG_INFO("风车转速已设置为: %d", windmillSpeed_);
}

/**
 * 设置灯亮度
 * @param brightness 亮度值（0-100，对应PWM值）
 */
void WindmillLight::setLightBrightness(int brightness) {
    // 限制亮度范围在0-100
    lightBrightness_ = constrain(brightness, 0, 100);
    
    // 如果灯是打开状态，应用新亮度
    if (lightOn_) {
        int targetPwm = percentToPwm(lightBrightness_, false);
        if (targetPwm > 0) {
            light_.forward(targetPwm); // 使用正转控制灯
        } else {
            light_.stop();
            lightOn_ = false;
        }
    }
    
    // 重置运行时间
    resetRunTime();
    
    LOG_INFO("灯亮度已设置为: %d", lightBrightness_);
}

/**
 * 获取当前风车状态
 */
bool WindmillLight::isWindmillOn() const {
    return windmillOn_;
}

/**
 * 获取当前灯状态
 */
bool WindmillLight::isLightOn() const {
    return lightOn_;
}

/**
 * 获取当前风车转速
 */
int WindmillLight::getWindmillSpeed() const {
    return windmillSpeed_;
}

/**
 * 获取当前灯亮度
 */
int WindmillLight::getLightBrightness() const {
    return lightBrightness_;
}

/**
 * 设置最大运行时间
 * @param minutes 最大运行时间（分钟）
 */
void WindmillLight::setMaxRunTime(int minutes) {
    // 限制最大运行时间在1-120分钟之间
    maxRunTime_ = constrain(minutes, 1, 120);
    
    // 保存到EEPROM
    EEPROM.write(EEPROM_MAX_RUNTIME_ADDR, maxRunTime_);
    EEPROM.commit();
    
    LOG_INFO("最大运行时间已设置为: %d分钟，并保存到EEPROM", maxRunTime_);
}

/**
 * 获取最大运行时间
 * @return 最大运行时间（分钟）
 */
int WindmillLight::getMaxRunTime() const {
    return maxRunTime_;
}

/**
 * 重置运行时间计时器
 */
void WindmillLight::resetRunTime() {
    runStartTime_ = millis();
    timedOut_ = false;
    LOG_INFO("运行时间已重置");
}

/**
 * 检查是否已达到最大运行时间
 * @return true表示已超时，false表示未超时
 */
bool WindmillLight::checkRunTimeTimeout() {
    if (timedOut_) {
        return true;
    }
    
    // 如果设备已关闭，不检查超时
    if (!windmillOn_ && !lightOn_) {
        return false;
    }
    
    // 计算已经运行的时间（毫秒）
    unsigned long elapsedTime = millis() - runStartTime_;
    
    // 计算最大运行时间（毫秒）
    unsigned long maxRunTimeMs = (unsigned long)maxRunTime_ * 60 * 1000;
    
    // 检查是否已超时
    if (elapsedTime >= maxRunTimeMs) {
        timedOut_ = true;
        LOG_INFO("已达到最大运行时间，自动关闭设备");
        
        // 达到最大运行时间后关闭所有设备
        turnAllOff();
        
        return true;
    }
    
    return false;
}

/**
 * 设置是否已超时
 * @param timedOut true表示已超时，false表示未超时
 */
void WindmillLight::setTimedOut(bool timedOut) {
    timedOut_ = timedOut;
}

/**
 * 检查是否已超时
 * @return true表示已超时，false表示未超时
 */
bool WindmillLight::isTimedOut() const {
    return timedOut_;
}

/**
 * 切换风车旋转方向
 */
void WindmillLight::toggleWindmillDirection() {
    windmillClockwise_ = !windmillClockwise_;
    LOG_INFO("风车旋转方向已切换为: %s", windmillClockwise_ ? "顺时针" : "逆时针");
    
    // 如果风车当前是打开状态，应用新方向
    if (windmillOn_) {
        int targetPwm = percentToPwm(windmillSpeed_, true);
        if (targetPwm > 0) {
            // 启动脉冲技术：切换方向时使用较高PWM值启动电机
            if (targetPwm < 150) {  // 如果目标PWM值较低，需要启动脉冲
                if (windmillClockwise_) {
                    windmill_.forward(180);  // 使用较高PWM值启动
                } else {
                    windmill_.reverse(180);  // 使用较高PWM值启动
                }
                delay(50);  // 延迟50ms让电机启动
            }
            // 然后设置目标转速和方向
            if (windmillClockwise_) {
                windmill_.forward(targetPwm);
            } else {
                windmill_.reverse(targetPwm);
            }
        }
    }
}

/**
 * 设置风车旋转方向
 * @param clockwise true表示顺时针，false表示逆时针
 */
void WindmillLight::setWindmillDirection(bool clockwise) {
    windmillClockwise_ = clockwise;
    LOG_INFO("风车旋转方向已设置为: %s", windmillClockwise_ ? "顺时针" : "逆时针");
    
    // 如果风车当前是打开状态，应用新方向
    if (windmillOn_) {
        int targetPwm = percentToPwm(windmillSpeed_, true);
        if (targetPwm > 0) {
            // 启动脉冲技术：切换方向时使用较高PWM值启动电机
            if (targetPwm < 150) {  // 如果目标PWM值较低，需要启动脉冲
                if (windmillClockwise_) {
                    windmill_.forward(180);  // 使用较高PWM值启动
                } else {
                    windmill_.reverse(180);  // 使用较高PWM值启动
                }
                delay(50);  // 延迟50ms让电机启动
            }
            // 然后设置目标转速和方向
            if (windmillClockwise_) {
                windmill_.forward(targetPwm);
            } else {
                windmill_.reverse(targetPwm);
            }
        }
    }
}

/**
 * 获取当前风车旋转方向
 * @return true表示顺时针，false表示逆时针
 */
bool WindmillLight::getWindmillDirection() const {
    return windmillClockwise_;
}

/**
 * 将0-100的值转换为0-255的PWM值
 * @param percent 百分比值（0-100）
 * @param isMotor 是否为电机（true为电机，false为灯）
 */
int WindmillLight::percentToPwm(int percent, bool isMotor) const {
    // 确保输入在0-100范围内
    percent = constrain(percent, 0, 100);
    
    if (percent == 0) {
        return 0;  // 关闭状态
    }
    
    int pwmValue;
    if (isMotor) {
        // 电机的0-100对应PWM 105-205
        pwmValue = map(percent, 0, 100, 105, 205);
    } else {
        // 灯的0-100对应PWM 0-100
        pwmValue = percent;
    }
    
    return pwmValue;
}
