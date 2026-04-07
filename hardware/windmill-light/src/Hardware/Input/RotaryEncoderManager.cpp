#include "Hardware/Input/RotaryEncoderManager.h"
#include "Hardware/Input/RotaryEncoder.h"
#include "Log/LogUtil.h"

/**
 * 默认构造函数
 */
RotaryEncoderManager::RotaryEncoderManager() {
}

/**
 * 初始化旋转编码器管理器
 * @param pinPairs 旋转编码器引脚对列表，格式：{A相引脚, B相引脚, A相引脚, B相引脚, ...}
 */
void RotaryEncoderManager::init(const std::vector<int>& pinPairs) {
    if (pinPairs.size() % 2 != 0) {
        LOG_ERROR("旋转编码器引脚对数量必须是偶数，当前数量: %d", pinPairs.size());
        return;
    }
    
    for (size_t i = 0; i < pinPairs.size(); i += 2) {
        int pinA = pinPairs[i];
        int pinB = pinPairs[i + 1];
        addEncoder(pinA, pinB);
    }
}

/**
 * 初始化单个旋转编码器
 * @param pinA A相引脚
 * @param pinB B相引脚
 * @param pulsesPerRev 每圈脉冲数，默认24
 */
void RotaryEncoderManager::addEncoder(int pinA, int pinB, int pulsesPerRev) {
    encoders_.emplace_back(pinA, pinB, pulsesPerRev);
    encoders_.back().init();
    LOG_INFO("旋转编码器%d初始化完成，引脚A: %d, 引脚B: %d, 脉冲/圈: %d", 
             encoders_.size() - 1, pinA, pinB, pulsesPerRev);
}

/**
 * 扫描所有旋转编码器状态
 */
void RotaryEncoderManager::scan() {
    for (auto& encoder : encoders_) {
        encoder.scan();
    }
}

/**
 * 设置指定旋转编码器的回调函数
 * @param index 旋转编码器索引
 * @param callback 回调函数
 */
void RotaryEncoderManager::setCallback(int index, typename RotaryEncoder::RotaryCallback callback) {
    if (index >= 0 && static_cast<size_t>(index) < encoders_.size()) {
        encoders_[index].setCallback(callback);
        LOG_INFO("旋转编码器%d回调函数设置完成", index);
    } else {
        LOG_ERROR("旋转编码器索引%d无效，当前编码器数量: %d", index, encoders_.size());
    }
}

/**
 * 设置所有旋转编码器的通用回调函数
 * @param callback 回调函数
 */
void RotaryEncoderManager::setAllCallbacks(typename RotaryEncoder::RotaryCallback callback) {
    for (size_t i = 0; i < encoders_.size(); i++) {
        encoders_[i].setCallback(callback);
    }
    LOG_INFO("所有旋转编码器回调函数设置完成，总数: %d", encoders_.size());
}

/**
 * 获取指定旋转编码器对象
 * @param index 旋转编码器索引
 * @return 旋转编码器对象引用
 */
RotaryEncoder& RotaryEncoderManager::getEncoder(int index) {
    if (index >= 0 && static_cast<size_t>(index) < encoders_.size()) {
        return encoders_[index];
    }
    LOG_ERROR("旋转编码器索引%d无效，返回第一个编码器", index);
    return encoders_[0];
}

/**
 * 获取旋转编码器数量
 * @return 旋转编码器数量
 */
size_t RotaryEncoderManager::getEncoderCount() const {
    return encoders_.size();
}

/**
 * 重置所有旋转编码器的计数器
 */
void RotaryEncoderManager::resetAll() {
    for (auto& encoder : encoders_) {
        encoder.reset();
    }
    LOG_INFO("所有旋转编码器计数器已重置，总数: %d", encoders_.size());
}

/**
 * 重置指定旋转编码器的计数器
 * @param index 旋转编码器索引
 */
void RotaryEncoderManager::reset(int index) {
    if (index >= 0 && static_cast<size_t>(index) < encoders_.size()) {
        encoders_[index].reset();
        LOG_INFO("旋转编码器%d计数器已重置", index);
    } else {
        LOG_ERROR("旋转编码器索引%d无效，当前编码器数量: %d", index, encoders_.size());
    }
}
