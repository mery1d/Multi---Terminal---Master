#ifndef L298N_H
#define L298N_H

#include <Arduino.h>

class L298N {
private:
    int _in1Pin;
    int _in2Pin;
    int _pwmChannel1;
    int _pwmChannel2;
    int _frequency;
    int _resolution;

public:
    // 构造函数
    L298N(int in1Pin, int in2Pin, int pwmChannel1, int pwmChannel2);
    
    // 初始化函数
    void begin(int frequency = 5000, int resolution = 8);
    
    // 电机正转
    void forward(int speed);
    
    // 电机反转
    void reverse(int speed);
    
    // 电机停止
    void stop();
    
    // 电机刹车
    void brake();
};

#endif // L298N_H
