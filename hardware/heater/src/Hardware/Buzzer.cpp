#define LOG_MODULE_NAME "BUZZER"
#define LOG_MODULE_ENABLE LOG_MODULE_BUZZER
#define LOG_MODULE_DISABLE 0  // 修复：启用模块日志

#include <Arduino.h>
#include <driver/ledc.h>
#include "../../include/Hardware/Buzzer.h"
#include "../../include/Log/LogUtil.h"

// 蜂鸣器音效参数配置
#define BUZZER_SOUND_CONFIRM_FREQ     1000   // 确认音频率(Hz)
#define BUZZER_SOUND_CONFIRM_DURATION 150    // 确认音持续时间(ms)
#define BUZZER_SOUND_CONFIRM_REPEAT   1      // 确认音重复次数

#define BUZZER_SOUND_WARNING_FREQ     1500   // 警告音频率(Hz)
#define BUZZER_SOUND_WARNING_DURATION 300    // 警告音持续时间(ms)
#define BUZZER_SOUND_WARNING_REPEAT   2      // 警告音重复次数

#define BUZZER_SOUND_ALARM_HIGH_FREQ  2000   // 警报音高频(Hz)
#define BUZZER_SOUND_ALARM_LOW_FREQ   1000   // 警报音低频(Hz)
#define BUZZER_SOUND_ALARM_DURATION   500    // 警报音持续时间(ms)
#define BUZZER_SOUND_ALARM_INTERVAL   100    // 警报音间隔(ms)
#define BUZZER_SOUND_ALARM_REPEAT     5      // 警报音重复次数

#define BUZZER_SOUND_TEMP_HIGH_FREQ   1800   // 高温警告频率(Hz)
#define BUZZER_SOUND_TEMP_HIGH_DURATION 1000 // 高温警告持续时间(ms)
#define BUZZER_SOUND_TEMP_HIGH_REPEAT 3      // 高温警告重复次数

#define BUZZER_SOUND_GAS_LEAK_FREQ    2500   // 气体泄漏警告频率(Hz)
#define BUZZER_SOUND_GAS_LEAK_DURATION 1500  // 气体泄漏警告持续时间(ms)
#define BUZZER_SOUND_GAS_LEAK_REPEAT  5      // 气体泄漏警告重复次数

#define BUZZER_SOUND_POWER_ON_FREQ    1200   // 开机音频率(Hz)
#define BUZZER_SOUND_POWER_ON_DURATION 300   // 开机音持续时间(ms)
#define BUZZER_SOUND_POWER_ON_REPEAT  1      // 开机音重复次数

#define BUZZER_SOUND_POWER_OFF_FREQ   800    // 关机音频率(Hz)
#define BUZZER_SOUND_POWER_OFF_DURATION 500  // 关机音持续时间(ms)
#define BUZZER_SOUND_POWER_OFF_REPEAT 1      // 关机音重复次数

#define BUZZER_SOUND_MODE_SWITCH_FREQ 1500   // 模式切换音频率(Hz)
#define BUZZER_SOUND_MODE_SWITCH_DURATION 200 // 模式切换音持续时间(ms)
#define BUZZER_SOUND_MODE_SWITCH_REPEAT 2    // 模式切换音重复次数

#define BUZZER_SOUND_STARTUP_FREQ     1000   // 启动音频率(Hz)
#define BUZZER_SOUND_STARTUP_DURATION 200    // 启动音持续时间(ms)
#define BUZZER_SOUND_STARTUP_REPEAT   3      // 启动音重复次数

#define BUZZER_SOUND_SHUTDOWN_FREQ    700    // 关闭音频率(Hz)
#define BUZZER_SOUND_SHUTDOWN_DURATION 400   // 关闭音持续时间(ms)
#define BUZZER_SOUND_SHUTDOWN_REPEAT  1      // 关闭音重复次数

// 构造函数
Buzzer::Buzzer(uint8_t pin) {
    _pin = pin;
    _channel = BUZZER_DEFAULT_CHANNEL;
    _isEnabled = true;
    _volume = 50; // 默认音量50%
    _state = BUZZER_STATE_IDLE;
    _currentSound = BUZZER_SOUND_NONE;
    _callback = nullptr;
    
    // 音效播放控制
    _soundStartTime = 0;
    _soundDuration = 0;
    _soundRepeatCount = 1;
    _soundRepeatDone = 0;
    _soundHighFreq = false;
    
    // 当前音效参数
    _frequency = BUZZER_DEFAULT_FREQUENCY;
    _dutyCycle = BUZZER_DEFAULT_DUTY_CYCLE;
    
    LOG_DEBUG("蜂鸣器构造函数: 引脚=%d", _pin);
}

// 析构函数
Buzzer::~Buzzer() {
    // 确保蜂鸣器关闭
    _stopSoundSegment();
    LOG_DEBUG("蜂鸣器析构函数");
}

// 初始化蜂鸣器
void Buzzer::init() {
    // 立即设置引脚为数字输出并关闭，避免任何可能的噪声
    pinMode(_pin, OUTPUT);
    digitalWrite(_pin, LOW);
    
    // 断开任何可能存在的PWM连接
    ledcDetachPin(_pin);
    
    // 配置PWM通道（但不激活）
    ledcSetup(_channel, BUZZER_DEFAULT_FREQUENCY, 10);  // 10位分辨率
    
    // 初始化状态
    _isEnabled = false;
    _state = BUZZER_STATE_IDLE;
    
    // 确保初始音量设置正确
            _volume = 50;  // 与构造函数保持一致
            _dutyCycle = BUZZER_DEFAULT_DUTY_CYCLE * _volume / 100;
    
    LOG_INFO("蜂鸣器初始化完成，通道=%d, 引脚=%d, 音量=%d%%", 
             _channel, _pin, _volume);
}

// 更新蜂鸣器状态（非阻塞）
void Buzzer::loop() {
    // 如果蜂鸣器未启用或当前未播放音效，则直接返回
    if (!_isEnabled || _state == BUZZER_STATE_IDLE) {
        return;
    }
    
    // 处理当前音效播放
    _processCurrentSound();
}

// 播放指定类型的音效
bool Buzzer::playSound(BuzzerSoundType soundType, uint8_t repeatCount) {
    // 如果蜂鸣器未启用或音效类型为NONE，则直接返回
    if (!_isEnabled || soundType == BUZZER_SOUND_NONE) {
        LOG_WARN("无法播放音效: 蜂鸣器未启用或音效类型为NONE");
        return false;
    }
    
    // 如果当前正在播放其他音效，则先停止
    if (_state == BUZZER_STATE_PLAYING) {
        stop();
    }
    
    // 设置当前音效
    _currentSound = soundType;
    _soundRepeatCount = repeatCount;
    _soundRepeatDone = 0;
    _soundHighFreq = false;
    _state = BUZZER_STATE_PLAYING;
    
    // 获取音效参数
    uint32_t frequency, duration;
    uint16_t dutyCycle;
    bool isAlternating;
    
    isAlternating = _getSoundParameters(soundType, frequency, duration, dutyCycle, _soundHighFreq);
    
    // 启动音效播放
    _frequency = frequency;
    _dutyCycle = dutyCycle;
    _soundDuration = duration;
    _soundStartTime = millis();
    
    _startSoundSegment(frequency, duration, dutyCycle);
    _triggerCallback(BUZZER_EVENT_START, soundType);
    
    LOG_INFO("播放音效: 类型=%d, 重复=%d次", soundType, repeatCount);
    
    return true;
}

// 播放自定义音效
bool Buzzer::playCustomSound(uint32_t frequency, uint32_t duration, uint8_t repeatCount) {
    // 如果蜂鸣器未启用，则直接返回
    if (!_isEnabled) {
        LOG_WARN("无法播放自定义音效: 蜂鸣器未启用");
        return false;
    }
    
    // 如果当前正在播放其他音效，则先停止
    if (_state == BUZZER_STATE_PLAYING) {
        stop();
    }
    
    // 设置当前音效
    _currentSound = BUZZER_SOUND_CUSTOM;
    _soundRepeatCount = repeatCount;
    _soundRepeatDone = 0;
    _soundHighFreq = false;
    _state = BUZZER_STATE_PLAYING;
    
    // 设置自定义音效参数
    _frequency = frequency;
    _dutyCycle = BUZZER_DEFAULT_DUTY_CYCLE * _volume / 100;  // 根据音量调整占空比
    _soundDuration = duration;
    _soundStartTime = millis();
    
    _startSoundSegment(frequency, duration, _dutyCycle);
    _triggerCallback(BUZZER_EVENT_START, BUZZER_SOUND_CUSTOM);
    
    LOG_INFO("播放自定义音效: 频率=%dHz, 持续=%dms, 重复=%d次", 
             frequency, duration, repeatCount);
    
    return true;
}

// 停止当前播放
void Buzzer::stop() {
    if (_state != BUZZER_STATE_IDLE) {
        _stopSoundSegment();
        _state = BUZZER_STATE_IDLE;
        _currentSound = BUZZER_SOUND_NONE;
        _triggerCallback(BUZZER_EVENT_STOP, _currentSound);
        
        // 强制断开PWM连接
        ledcDetachPin(_pin);
        pinMode(_pin, OUTPUT);
        digitalWrite(_pin, LOW);
        
        LOG_INFO("停止音效播放");
    }
}

// 设置音量级别 (0-100)
void Buzzer::setVolume(uint8_t volume) {
    // 限制音量范围
    _volume = (volume > 100) ? 100 : volume;
    
    // 更新当前音效占空比
    if (_state != BUZZER_STATE_IDLE) {
        _dutyCycle = BUZZER_DEFAULT_DUTY_CYCLE * _volume / 100;
        // 如果当前正在播放，则更新PWM输出
        if (_isEnabled) {
            ledcWrite(_channel, _dutyCycle);
        }
    }
    
    LOG_DEBUG("设置音量: %d%%", _volume);
}

// 获取当前音量级别
uint8_t Buzzer::getVolume() {
    return _volume;
}

// 启用/禁用蜂鸣器
void Buzzer::setEnabled(bool enabled) {
    _isEnabled = enabled;
    
    // 如果禁用蜂鸣器，则停止当前播放
    if (!_isEnabled) {
        stop();
    }
    
    LOG_INFO("蜂鸣器%s", enabled ? "已启用" : "已禁用");
}

// 获取蜂鸣器是否启用
bool Buzzer::isEnabled() {
    return _isEnabled;
}

// 获取当前蜂鸣器状态
BuzzerState Buzzer::getState() {
    return _state;
}

// 设置事件回调函数
void Buzzer::setCallback(BuzzerCallback callback) {
    _callback = callback;
    LOG_DEBUG("蜂鸣器回调函数已设置");
}

// 获取当前播放的音效类型
BuzzerSoundType Buzzer::getCurrentSoundType() {
    return _currentSound;
}

// 启动单个音效段
void Buzzer::_startSoundSegment(uint32_t frequency, uint32_t duration, uint16_t dutyCycle) {
    // 如果蜂鸣器未启用，则直接返回
    if (!_isEnabled) {
        return;
    }
    
    // 重新连接PWM通道
    if (digitalRead(_pin) == LOW) {
        // 如果之前是数字LOW状态，则重新连接PWM
        ledcAttachPin(_pin, _channel);
    }
    
    // 设置PWM频率
    ledcWriteTone(_channel, frequency);
    
    // 设置PWM占空比（音量）
    ledcWrite(_channel, dutyCycle);
    
    LOG_DEBUG("启动音效段: 频率=%dHz, 持续=%dms, 占空比=%d", 
              frequency, duration, dutyCycle);
}

// 停止当前音效段
void Buzzer::_stopSoundSegment() {
    // 设置PWM占空比为0，关闭蜂鸣器
    ledcWrite(_channel, 0);
    
    // 强制断开PWM连接
    ledcDetachPin(_pin);
    pinMode(_pin, OUTPUT);
    digitalWrite(_pin, LOW);
    
    LOG_DEBUG("停止音效段");
}

// 触发事件回调
void Buzzer::_triggerCallback(BuzzerEvent event, BuzzerSoundType soundType) {
    if (_callback != nullptr) {
        _callback(event, soundType);
    }
}

// 处理音效播放逻辑
void Buzzer::_processCurrentSound() {
    // 如果当前未播放音效，则直接返回
    if (_state != BUZZER_STATE_PLAYING) {
        return;
    }
    
    // 检查是否需要切换到下一个音效段或重复音效
    unsigned long currentTime = millis();
    unsigned long elapsedTime = currentTime - _soundStartTime;
    
    // 如果当前音效段持续时间已到
    if (elapsedTime >= _soundDuration) {
        // 停止当前音效段
        _stopSoundSegment();
        
        // 检查是否需要重复播放
        _soundRepeatDone++;
        
        if (_soundRepeatDone < _soundRepeatCount) {
            // 需要重复播放，获取音效参数
            uint32_t frequency, duration;
            uint16_t dutyCycle;
            bool isAlternating;
            
            isAlternating = _getSoundParameters(_currentSound, frequency, duration, dutyCycle, _soundHighFreq);
            
            // 如果是交替音效（如警报音），则切换频率状态
            if (isAlternating) {
                _soundHighFreq = !_soundHighFreq;
                // 重新获取音效参数，确保使用正确的频率
                _getSoundParameters(_currentSound, frequency, duration, dutyCycle, _soundHighFreq);
            }
            
            // 启动下一段音效
            _frequency = frequency;
            _dutyCycle = dutyCycle;
            _soundDuration = duration;
            _soundStartTime = currentTime;
            
            _startSoundSegment(_frequency, _soundDuration, _dutyCycle);
            
            LOG_DEBUG("重复播放音效: 第%d/%d次", _soundRepeatDone, _soundRepeatCount);
        } else {
            // 音效播放完成
            _state = BUZZER_STATE_IDLE;
            _currentSound = BUZZER_SOUND_NONE;
            _triggerCallback(BUZZER_EVENT_SOUND_PLAYED, _currentSound);
            
            LOG_INFO("音效播放完成");
        }
    }
}

// 获取音效对应的频率和持续时间
bool Buzzer::_getSoundParameters(BuzzerSoundType soundType, uint32_t& frequency, 
                                uint32_t& duration, uint16_t& dutyCycle, bool& isHighFreq) {
    bool isAlternating = false; // 默认不是交替音效
    
    // 根据音效类型设置参数
    switch (soundType) {
        case BUZZER_SOUND_CONFIRM:
            frequency = BUZZER_SOUND_CONFIRM_FREQ;
            duration = BUZZER_SOUND_CONFIRM_DURATION;
            isAlternating = false;
            break;
            
        case BUZZER_SOUND_WARNING:
            frequency = BUZZER_SOUND_WARNING_FREQ;
            duration = BUZZER_SOUND_WARNING_DURATION;
            isAlternating = false;
            break;
            
        case BUZZER_SOUND_ALARM:
            // 交替音效：高低频交替
            if (isHighFreq) {
                frequency = BUZZER_SOUND_ALARM_HIGH_FREQ;
            } else {
                frequency = BUZZER_SOUND_ALARM_LOW_FREQ;
            }
            duration = BUZZER_SOUND_ALARM_DURATION;
            isAlternating = true;
            break;
            
        case BUZZER_SOUND_TEMPERATURE_HIGH:
            frequency = BUZZER_SOUND_TEMP_HIGH_FREQ;
            duration = BUZZER_SOUND_TEMP_HIGH_DURATION;
            isAlternating = false;
            break;
            
        case BUZZER_SOUND_GAS_LEAK:
            frequency = BUZZER_SOUND_GAS_LEAK_FREQ;
            duration = BUZZER_SOUND_GAS_LEAK_DURATION;
            isAlternating = false;
            break;
            
        case BUZZER_SOUND_POWER_ON:
            frequency = BUZZER_SOUND_POWER_ON_FREQ;
            duration = BUZZER_SOUND_POWER_ON_DURATION;
            isAlternating = false;
            break;
            
        case BUZZER_SOUND_POWER_OFF:
            frequency = BUZZER_SOUND_POWER_OFF_FREQ;
            duration = BUZZER_SOUND_POWER_OFF_DURATION;
            isAlternating = false;
            break;
            
        case BUZZER_SOUND_MODE_SWITCH:
            frequency = BUZZER_SOUND_MODE_SWITCH_FREQ;
            duration = BUZZER_SOUND_MODE_SWITCH_DURATION;
            isAlternating = false;
            break;
            
        case BUZZER_SOUND_STARTUP:
            frequency = BUZZER_SOUND_STARTUP_FREQ;
            duration = BUZZER_SOUND_STARTUP_DURATION;
            isAlternating = false;
            break;
            
        case BUZZER_SOUND_SHUTDOWN:
            frequency = BUZZER_SOUND_SHUTDOWN_FREQ;
            duration = BUZZER_SOUND_SHUTDOWN_DURATION;
            isAlternating = false;
            break;
            
        case BUZZER_SOUND_CUSTOM:
            // 自定义音效使用当前设置的参数
            frequency = _frequency;
            duration = _soundDuration;
            isAlternating = false;
            break;
            
        default:
            frequency = BUZZER_DEFAULT_FREQUENCY;
            duration = 100;
            isAlternating = false;
            break;
    }
    
    // 计算占空比（音量）
    dutyCycle = BUZZER_DEFAULT_DUTY_CYCLE * _volume / 100;
    
    return isAlternating;
}