#ifndef ROTARY_ENCODER_H
#define ROTARY_ENCODER_H

#include <Arduino.h>

#define ENCODER_PULSES_PER_REV  24  // 旋转编码器每圈脉冲数

/**
 * 旋转方向枚举
 */
enum RotaryDirection {
    ROTARY_NONE,     // 无旋转
    ROTARY_CW,       // 顺时针
    ROTARY_CCW       // 逆时针
};

/**
 * 旋转编码器类
 * 支持24脉冲旋转编码器，可检测旋转方向和角度
 */
class RotaryEncoder {
public:
    /**
     * 构造函数
     * @param pinA A相引脚（D1）
     * @param pinB B相引脚（D2）
     * @param pulsesPerRev 每圈脉冲数，默认24
     */
    RotaryEncoder(int pinA, int pinB, int pulsesPerRev = ENCODER_PULSES_PER_REV);
    
    /**
     * 初始化旋转编码器
     */
    void init();
    
    /**
     * 扫描旋转编码器状态（需要在loop中调用）
     */
    void scan();
    
    /**
     * 获取当前旋转方向
     * @return 旋转方向
     */
    RotaryDirection getDirection() const;
    
    /**
     * 获取当前旋转角度（度）
     * @return 旋转角度（0-360度）
     */
    float getAngle() const;
    
    /**
     * 获取当前脉冲计数
     * @return 脉冲计数（正数表示顺时针，负数表示逆时针）
     */
    int getPulseCount() const;
    
    /**
     * 获取旋转圈数
     * @return 旋转圈数（正数表示顺时针，负数表示逆时针）
     */
    int getRevolutions() const;
    
    /**
     * 重置计数器
     */
    void reset();
    
    /**
     * 设置回调函数
     * @param callback 回调函数指针
     */
    typedef void (*RotaryCallback)(RotaryDirection direction, float angle);
    void setCallback(RotaryCallback callback);

private:
    int pinA_;                  // A相引脚
    int pinB_;                  // B相引脚
    int pulsesPerRev_;          // 每圈脉冲数
    RotaryCallback callback_;   // 回调函数
    
    int pulseCount_;            // 脉冲计数
    int lastStateA_;            // 上次A相状态
    int lastStateB_;            // 上次B相状态
    RotaryDirection direction_; // 当前旋转方向
    float angle_;               // 当前角度
    float lastReportedAngle_;   // 上次报告的角度
    const float reportInterval_ = 30.0f; // 报告间隔（度）
    
    /**
     * 更新角度
     */
    void updateAngle();
    
    /**
     * 触发回调函数
     */
    void triggerCallback();
};

#endif
