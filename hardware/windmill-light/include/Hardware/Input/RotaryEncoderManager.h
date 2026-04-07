#ifndef ROTARY_ENCODER_MANAGER_H
#define ROTARY_ENCODER_MANAGER_H

#include <Arduino.h>
#include <vector>
#include "Hardware/Input/RotaryEncoder.h"

/**
 * 旋转编码器管理器类
 * 支持管理多个旋转编码器，根据传入的引脚参数数量自动创建对应数量的旋转编码器
 */
class RotaryEncoderManager {
public:
    /**
     * 默认构造函数
     */
    RotaryEncoderManager();
    
    /**
     * 可变参数构造函数
     * @param pinPairs 旋转编码器引脚对列表，格式：{A相引脚, B相引脚, A相引脚, B相引脚, ...}
     */
    template<typename... Args>
    RotaryEncoderManager(Args... pinPairs) {
        init(std::vector<int>{static_cast<int>(pinPairs)...});
    }
    
    /**
     * 初始化旋转编码器管理器
     * @param pinPairs 旋转编码器引脚对列表，格式：{A相引脚, B相引脚, A相引脚, B相引脚, ...}
     */
    void init(const std::vector<int>& pinPairs);
    
    /**
     * 初始化单个旋转编码器
     * @param pinA A相引脚
     * @param pinB B相引脚
     * @param pulsesPerRev 每圈脉冲数，默认24
     */
    void addEncoder(int pinA, int pinB, int pulsesPerRev = 24);
    
    /**
     * 扫描所有旋转编码器状态
     */
    void scan();
    
    /**
     * 设置指定旋转编码器的回调函数
     * @param index 旋转编码器索引
     * @param callback 回调函数
     */
    void setCallback(int index, typename RotaryEncoder::RotaryCallback callback);
    
    /**
     * 设置所有旋转编码器的通用回调函数
     * @param callback 回调函数
     */
    void setAllCallbacks(typename RotaryEncoder::RotaryCallback callback);
    
    /**
     * 获取指定旋转编码器对象
     * @param index 旋转编码器索引
     * @return 旋转编码器对象引用
     */
    RotaryEncoder& getEncoder(int index);
    
    /**
     * 获取旋转编码器数量
     * @return 旋转编码器数量
     */
    size_t getEncoderCount() const;
    
    /**
     * 重置所有旋转编码器的计数器
     */
    void resetAll();
    
    /**
     * 重置指定旋转编码器的计数器
     * @param index 旋转编码器索引
     */
    void reset(int index);
    
private:
    std::vector<RotaryEncoder> encoders_;  // 旋转编码器对象列表
};

#endif
