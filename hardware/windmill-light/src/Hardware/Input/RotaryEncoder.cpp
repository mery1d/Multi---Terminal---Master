#include "Hardware/Input/RotaryEncoder.h"
#include "Log/LogUtil.h"

RotaryEncoder::RotaryEncoder(int pinA, int pinB, int pulsesPerRev)
    : pinA_(pinA)
    , pinB_(pinB)
    , pulsesPerRev_(pulsesPerRev)
    , callback_(nullptr)
    , pulseCount_(0)
    , lastStateA_(HIGH)
    , lastStateB_(HIGH)
    , direction_(ROTARY_NONE)
    , angle_(0.0f)
    , lastReportedAngle_(0.0f) {
}

void RotaryEncoder::init() {
    // 直接配置引脚为输入上拉模式，适用于所有GPIO引脚
    // 包括ESP32C3的GPIO4和GPIO5
    pinMode(pinA_, INPUT_PULLUP);
    pinMode(pinB_, INPUT_PULLUP);
    
    // 读取初始状态
    lastStateA_ = digitalRead(pinA_);
    lastStateB_ = digitalRead(pinB_);
    
    // 重置计数器
    pulseCount_ = 0;
    angle_ = 0.0f;
    lastReportedAngle_ = 0.0f;
    direction_ = ROTARY_NONE;
    
    // 输出初始化信息
    LOG_INFO("旋转编码器初始化完成，引脚A: %d, 引脚B: %d", pinA_, pinB_);
}

void RotaryEncoder::scan() {
    // 获取当前时间戳
    unsigned long currentTime = millis();
    
    // 读取当前A相和B相的状态
    int currentStateA = digitalRead(pinA_);
    int currentStateB = digitalRead(pinB_);
    
    // 检查是否有状态变化
    if (currentStateA != lastStateA_ || currentStateB != lastStateB_) {
        // 添加小延迟去抖（增加到200微秒以增强抗干扰能力）
        delayMicroseconds(200);

        // 重新读取状态确认
        int newStateA = digitalRead(pinA_);
        int newStateB = digitalRead(pinB_);

        // 确认状态确实发生了变化
        if (newStateA != lastStateA_ || newStateB != lastStateB_) {
            // 使用4状态解码算法，更可靠
            // 只在A相边沿变化时解码
            if (lastStateA_ != newStateA) {
                // A相状态变化
                if (newStateA != newStateB) {
                    // A != B 表示顺时针旋转
                    pulseCount_++;
                    direction_ = ROTARY_CW;
                    updateAngle();
                    // 注释掉旋转编码器详细日志
                    // LOG_INFO("[编码器%d,%d] 顺时针旋转 - 时间: %lu, 脉冲计数: %d, 角度: %.1f°, A: %d, B: %d",
                    //          pinA_, pinB_, millis(), pulseCount_, angle_, newStateA, newStateB);
                    triggerCallback();
                } else {
                    // A == B 表示逆时针旋转
                    pulseCount_--;
                    direction_ = ROTARY_CCW;
                    updateAngle();
                    // 注释掉旋转编码器详细日志
                    // LOG_INFO("[编码器%d,%d] 逆时针旋转 - 时间: %lu, 脉冲计数: %d, 角度: %.1f°, A: %d, B: %d",
                    //          pinA_, pinB_, millis(), pulseCount_, angle_, newStateA, newStateB);
                    triggerCallback();
                }
            }

            // 更新状态
            lastStateA_ = newStateA;
            lastStateB_ = newStateB;
        }
    }
}

RotaryDirection RotaryEncoder::getDirection() const {
    return direction_;
}

float RotaryEncoder::getAngle() const {
    return angle_;
}

int RotaryEncoder::getPulseCount() const {
    return pulseCount_;
}

int RotaryEncoder::getRevolutions() const {
    return pulseCount_ / pulsesPerRev_;
}

void RotaryEncoder::reset() {
    pulseCount_ = 0;
    angle_ = 0.0f;
    lastReportedAngle_ = 0.0f;
    direction_ = ROTARY_NONE;
}

void RotaryEncoder::updateAngle() {
    float anglePerPulse = 360.0f / pulsesPerRev_;
    angle_ = pulseCount_ * anglePerPulse;
    
    while (angle_ < 0) {
        angle_ += 360.0f;
    }
    while (angle_ >= 360.0f) {
        angle_ -= 360.0f;
    }
}

void RotaryEncoder::setCallback(RotaryCallback callback) {
    callback_ = callback;
}

void RotaryEncoder::triggerCallback() {
    if (callback_ != nullptr) {
        // 计算当前角度与上次报告角度的差值
        float angleDiff = angle_ - lastReportedAngle_;
        
        // 处理角度跨越360度的情况
        if (angleDiff > 180) {
            angleDiff -= 360;
        } else if (angleDiff < -180) {
            angleDiff += 360;
        }
        
        // 检查是否达到报告间隔
        if (fabs(angleDiff) >= reportInterval_) {
            // 更新上次报告的角度
            lastReportedAngle_ = angle_;
            // 触发回调
            callback_(direction_, angle_);
        }
    }
}
