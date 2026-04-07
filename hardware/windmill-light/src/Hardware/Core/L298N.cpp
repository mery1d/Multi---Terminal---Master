// 模块日志配置
#define LOG_MODULE_NAME "L298N"
#include "Log/LogUtil.h"
#include "Hardware/Core/L298N.h"

// 构造函数
L298N::L298N(int in1Pin, int in2Pin, int pwmChannel1, int pwmChannel2) {
    _in1Pin = in1Pin;
    _in2Pin = in2Pin;
    _pwmChannel1 = pwmChannel1;
    _pwmChannel2 = pwmChannel2;
    _frequency = 5000;
    _resolution = 8;
}

// 初始化函数
void L298N::begin(int frequency, int resolution) {
    _frequency = frequency;
    _resolution = resolution;
    
    // 配置引脚为输出模式
    pinMode(_in1Pin, OUTPUT);
    pinMode(_in2Pin, OUTPUT);
    
    // 初始化PWM通道
    ledcSetup(_pwmChannel1, _frequency, _resolution);
    ledcAttachPin(_in1Pin, _pwmChannel1);
    ledcSetup(_pwmChannel2, _frequency, _resolution);
    ledcAttachPin(_in2Pin, _pwmChannel2);
    
    // 初始化时停止电机
    stop();
}

// 电机正转
void L298N::forward(int speed) {
    // 确保速度值在有效范围内
    if (speed < 0) speed = 0;
    if (speed > 255) speed = 255;
    
    // 关闭反转通道
    ledcWrite(_pwmChannel2, 0);
    // 开启正转通道
    ledcWrite(_pwmChannel1, speed);
    // 确保IN2_PIN为低电平
    digitalWrite(_in2Pin, LOW);
    
    LOG_INFO("电机正转，速度：%d", speed);
}

// 电机反转
void L298N::reverse(int speed) {
    // 确保速度值在有效范围内
    if (speed < 0) speed = 0;
    if (speed > 255) speed = 255;
    
    // 关闭正转通道
    ledcWrite(_pwmChannel1, 0);
    // 开启反转通道
    ledcWrite(_pwmChannel2, speed);
    // 确保IN1_PIN为低电平
    digitalWrite(_in1Pin, LOW);
    
    LOG_INFO("电机反转，速度：%d", speed);
}

// 电机停止
void L298N::stop() {
    // 关闭所有PWM通道
    ledcWrite(_pwmChannel1, 0);
    ledcWrite(_pwmChannel2, 0);
    // 设置所有引脚为低电平
    digitalWrite(_in1Pin, LOW);
    digitalWrite(_in2Pin, LOW);
    
    LOG_INFO("电机停止");
}

// 电机刹车
void L298N::brake() {
    // 关闭所有PWM通道
    ledcWrite(_pwmChannel1, 0);
    ledcWrite(_pwmChannel2, 0);
    // 设置所有引脚为高电平
    digitalWrite(_in1Pin, HIGH);
    digitalWrite(_in2Pin, HIGH);
    
    LOG_INFO("电机刹车");
}
