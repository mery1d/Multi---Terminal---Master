#ifndef BUZZER_H
#define BUZZER_H

#include <Arduino.h>

// 默认蜂鸣器引脚定义（可在创建对象时覆盖）
#define DEFAULT_BUZZER_PIN 35  // 默认蜂鸣器引脚

// 蜂鸣器配置
#define BUZZER_DEFAULT_FREQUENCY 2000  // 默认频率(Hz)
#define BUZZER_DEFAULT_DUTY_CYCLE 512   // 默认占空比(0-1023)
#define BUZZER_DEFAULT_CHANNEL 5        // 修改PWM通道避免与HVAC冲突 (原为0)

// 蜂鸣器音效类型
enum BuzzerSoundType {
    BUZZER_SOUND_NONE = 0,        // 无声音
    BUZZER_SOUND_CONFIRM,         // 确认音
    BUZZER_SOUND_WARNING,         // 警告音
    BUZZER_SOUND_ALARM,           // 警报音
    BUZZER_SOUND_TEMPERATURE_HIGH, // 高温警告
    BUZZER_SOUND_GAS_LEAK,        // 气体泄漏警告
    BUZZER_SOUND_POWER_ON,        // 开机音
    BUZZER_SOUND_POWER_OFF,       // 关机音
    BUZZER_SOUND_MODE_SWITCH,     // 模式切换音
    BUZZER_SOUND_STARTUP,         // 启动音
    BUZZER_SOUND_SHUTDOWN,        // 关闭音
    BUZZER_SOUND_CUSTOM           // 自定义音
};

// 蜂鸣器事件类型
enum BuzzerEvent {
    BUZZER_EVENT_START,      // 开始蜂鸣
    BUZZER_EVENT_STOP,       // 停止蜂鸣
    BUZZER_EVENT_SOUND_PLAYED // 音效播放完成
};

// 蜂鸣器状态
enum BuzzerState {
    BUZZER_STATE_IDLE,       // 空闲状态
    BUZZER_STATE_PLAYING,    // 播放中
    BUZZER_STATE_PAUSED      // 暂停状态
};

// 回调函数类型定义
typedef void (*BuzzerCallback)(BuzzerEvent event, BuzzerSoundType soundType);

/**
 * 智能取暖炉蜂鸣器类
 * 实现多类型音效控制，支持非阻塞式播放和音量调节
 */
class Buzzer {
public:
    /**
     * 构造函数
     * @param pin 蜂鸣器引脚
     */
    Buzzer(uint8_t pin = DEFAULT_BUZZER_PIN);
    ~Buzzer();
    
    /**
     * 初始化蜂鸣器
     */
    void init();
    
    /**
     * 更新蜂鸣器状态（非阻塞）
     * 应在主循环中频繁调用
     */
    void loop();
    
    /**
     * 播放指定类型的音效
     * @param soundType 音效类型
     * @param repeatCount 重复次数，默认1次
     * @return 成功返回true，失败返回false
     */
    bool playSound(BuzzerSoundType soundType, uint8_t repeatCount = 1);
    
    /**
     * 播放自定义音效
     * @param frequency 频率(Hz)
     * @param duration 持续时间(ms)
     * @param repeatCount 重复次数
     * @return 成功返回true，失败返回false
     */
    bool playCustomSound(uint32_t frequency, uint32_t duration, uint8_t repeatCount = 1);
    
    /**
     * 停止当前播放
     */
    void stop();
    
    /**
     * 设置音量级别 (0-100)
     * @param volume 音量级别，0为静音，100为最大音量
     */
    void setVolume(uint8_t volume);
    
    /**
     * 获取当前音量级别
     * @return 音量级别 (0-100)
     */
    uint8_t getVolume();
    
    /**
     * 启用/禁用蜂鸣器
     * @param enabled true启用，false禁用
     */
    void setEnabled(bool enabled);
    
    /**
     * 获取蜂鸣器是否启用
     * @return true启用，false禁用
     */
    bool isEnabled();
    
    /**
     * 获取当前蜂鸣器状态
     * @return 蜂鸣器状态
     */
    BuzzerState getState();
    
    /**
     * 设置事件回调函数
     * @param callback 回调函数指针
     */
    void setCallback(BuzzerCallback callback);
    
    /**
     * 获取当前播放的音效类型
     * @return 音效类型
     */
    BuzzerSoundType getCurrentSoundType();
    
private:
    uint8_t _pin;                  // 蜂鸣器引脚
    uint8_t _channel;              // PWM通道
    bool _isEnabled;               // 蜂鸣器是否启用
    uint8_t _volume;               // 音量级别 (0-100)
    BuzzerState _state;            // 当前状态
    BuzzerSoundType _currentSound; // 当前播放的音效
    BuzzerCallback _callback;      // 回调函数
    
    // 音效播放控制
    uint32_t _soundStartTime;      // 当前音效开始时间
    uint32_t _soundDuration;       // 当前音效持续时间
    uint8_t _soundRepeatCount;     // 需要重复次数
    uint8_t _soundRepeatDone;      // 已重复次数
    bool _soundHighFreq;           // 当前音效频率状态(用于交替音效)
    
    // 当前音效参数
    uint32_t _frequency;           // 当前频率(Hz)
    uint16_t _dutyCycle;           // 当前占空比(0-1023)
    
    /**
     * 启动单个音效段
     * @param frequency 频率(Hz)
     * @param duration 持续时间(ms)
     * @param dutyCycle 占空比(0-1023)
     */
    void _startSoundSegment(uint32_t frequency, uint32_t duration, uint16_t dutyCycle);
    
    /**
     * 停止当前音效段
     */
    void _stopSoundSegment();
    
    /**
     * 触发事件回调
     * @param event 事件类型
     * @param soundType 音效类型
     */
    void _triggerCallback(BuzzerEvent event, BuzzerSoundType soundType);
    
    /**
     * 处理音效播放逻辑
     */
    void _processCurrentSound();
    
    /**
     * 获取音效对应的频率和持续时间
     * @param soundType 音效类型
     * @param frequency 输出频率
     * @param duration 输出持续时间
     * @param dutyCycle 输出占空比
     * @param isHighFreq 当前频率状态(用于交替音效)
     * @return 是否为交替音效
     */
    bool _getSoundParameters(BuzzerSoundType soundType, uint32_t& frequency, 
                            uint32_t& duration, uint16_t& dutyCycle, bool& isHighFreq);
};

#endif // BUZZER_H