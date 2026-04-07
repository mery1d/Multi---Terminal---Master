// 添加模块名宏定义，用于日志识别
#define LOG_MODULE_NAME "HVAC"

#include <../include/Hardware/HeatingVentilation.h>
#include <../include/Log/LogUtil.h>

HeatingVentilation::HeatingVentilation(uint8_t heatingPin, uint8_t ventilationPin) {
    _heatingPin = heatingPin;
    _ventilationPin = ventilationPin;
    _temperature = 50;  // 默认50%温度
    _fanSpeed = 50;     // 默认50%风速
    _isPowerOn = true;  // 默认开机
    _isHeaterOn = true; // 默认加热丝开启
    _isFanOn = true;    // 默认风机开启
    _callback = nullptr;
}

void HeatingVentilation::init() {
    // 配置PWM
    ledcSetup(HEATER_CHANNEL, PWM_FREQ, PWM_RESOLUTION);
    ledcSetup(FAN_CHANNEL, PWM_FREQ, PWM_RESOLUTION);
    
    // 连接PWM通道到引脚
    ledcAttachPin(_heatingPin, HEATER_CHANNEL);
    ledcAttachPin(_ventilationPin, FAN_CHANNEL);
    
    // 初始化输出
    updateHeaterOutput();
    updateFanOutput();
    
    LOG_INFO("HeatingVentilation initialized: heatingPin=%d, ventilationPin=%d", _heatingPin, _ventilationPin);
    LOG_INFO("Initial state: Power=%s, Heater=%s, Fan=%s, Temp=%d, Speed=%d", 
             _isPowerOn ? "ON" : "OFF", _isHeaterOn ? "ON" : "OFF", _isFanOn ? "ON" : "OFF", 
             _temperature, _fanSpeed);
}

HeatingVentilation::~HeatingVentilation() {
    // 关闭所有输出
    setPower(false);
}

void HeatingVentilation::setCallback(HvacCallback callback) {
    _callback = callback;
}

void HeatingVentilation::setPower(bool on) {
    _isPowerOn = on;
    
    if (on) {
        // 整体开机时，保持之前的加热丝和风机状态
        updateHeaterOutput();
        updateFanOutput();
        notifyCallback(HVAC_EVENT_POWER_ON);
        LOG_INFO("HeatingVentilation: POWER ON - Temperature=%d, FanSpeed=%d, Heater=%s, Fan=%s", 
                 _temperature, _fanSpeed, _isHeaterOn ? "ON" : "OFF", _isFanOn ? "ON" : "OFF");
    } else {
        // 整体关机时，关闭加热丝和风机
        _isHeaterOn = false;
        _isFanOn = false;
        updateHeaterOutput();
        updateFanOutput();
        notifyCallback(HVAC_EVENT_POWER_OFF);
        LOG_INFO("HeatingVentilation: POWER OFF");
    }
}

bool HeatingVentilation::isPowerOn() const {
    return _isPowerOn;
}

void HeatingVentilation::setHeater(bool on) {
    _isHeaterOn = on;
    updateHeaterOutput();
    
    if (on) {
        notifyCallback(HVAC_EVENT_HEATER_ON);
        LOG_INFO("HeatingVentilation: HEATER ON - Temperature=%d", _temperature);
    } else {
        notifyCallback(HVAC_EVENT_HEATER_OFF);
        LOG_INFO("HeatingVentilation: HEATER OFF");
    }
}

bool HeatingVentilation::isHeaterOn() const {
    return _isHeaterOn;
}

void HeatingVentilation::setFan(bool on) {
    _isFanOn = on;
    updateFanOutput();
    
    if (on) {
        notifyCallback(HVAC_EVENT_FAN_ON);
        LOG_INFO("HeatingVentilation: FAN ON - Speed=%d", _fanSpeed);
    } else {
        notifyCallback(HVAC_EVENT_FAN_OFF);
        LOG_INFO("HeatingVentilation: FAN OFF");
    }
}

bool HeatingVentilation::isFanOn() const {
    return _isFanOn;
}

void HeatingVentilation::setTemperature(uint8_t level) {
    // 限制在0-100范围内
    if (level > 100) {
        level = 100;
    }
    
    _temperature = level;
    updateHeaterOutput();
    notifyCallback(HVAC_EVENT_TEMPERATURE_CHANGED);
    LOG_INFO("HeatingVentilation: Temperature changed to %d", _temperature);
}

uint8_t HeatingVentilation::getTemperature() const {
    return _temperature;
}

void HeatingVentilation::setFanSpeed(uint8_t level) {
    // 限制在0-100范围内
    if (level > 100) {
        level = 100;
    }
    
    _fanSpeed = level;
    updateFanOutput();
    notifyCallback(HVAC_EVENT_FAN_SPEED_CHANGED);
    LOG_INFO("HeatingVentilation: Fan speed changed to %d", _fanSpeed);
}

uint8_t HeatingVentilation::getFanSpeed() const {
    return _fanSpeed;
}

void HeatingVentilation::increaseOverall(uint8_t delta) {
    uint8_t tempChanged = _temperature;
    uint8_t speedChanged = _fanSpeed;
    
    // 增加温度档位
    if (_temperature + delta <= 100) {
        _temperature += delta;
        tempChanged = delta;
    } else {
        _temperature = 100;
        tempChanged = 100 - _temperature;
    }
    
    // 增加风速档位
    if (_fanSpeed + delta <= 100) {
        _fanSpeed += delta;
        speedChanged = delta;
    } else {
        _fanSpeed = 100;
        speedChanged = 100 - _fanSpeed;
    }
    
    updateHeaterOutput();
    updateFanOutput();
    
    if (tempChanged > 0) {
        notifyCallback(HVAC_EVENT_TEMPERATURE_CHANGED);
    }
    if (speedChanged > 0) {
        notifyCallback(HVAC_EVENT_FAN_SPEED_CHANGED);
    }
    
    LOG_INFO("HeatingVentilation: Overall increased by %d - Temperature=%d, FanSpeed=%d", 
             delta, _temperature, _fanSpeed);
}

void HeatingVentilation::decreaseOverall(uint8_t delta) {
    uint8_t tempChanged = _temperature;
    uint8_t speedChanged = _fanSpeed;
    
    // 减少温度档位
    if (_temperature >= delta) {
        _temperature -= delta;
        tempChanged = delta;
    } else {
        _temperature = 0;
        tempChanged = tempChanged;
    }
    
    // 减少风速档位
    if (_fanSpeed >= delta) {
        _fanSpeed -= delta;
        speedChanged = delta;
    } else {
        _fanSpeed = 0;
        speedChanged = speedChanged;
    }
    
    updateHeaterOutput();
    updateFanOutput();
    
    if (tempChanged > 0) {
        notifyCallback(HVAC_EVENT_TEMPERATURE_CHANGED);
    }
    if (speedChanged > 0) {
        notifyCallback(HVAC_EVENT_FAN_SPEED_CHANGED);
    }
    
    LOG_INFO("HeatingVentilation: Overall decreased by %d - Temperature=%d, FanSpeed=%d", 
             delta, _temperature, _fanSpeed);
}

void HeatingVentilation::increaseTemperature(uint8_t delta) {
    if (_temperature + delta <= 100) {
        _temperature += delta;
    } else {
        _temperature = 100;
    }
    
    updateHeaterOutput();
    notifyCallback(HVAC_EVENT_TEMPERATURE_CHANGED);
    LOG_INFO("HeatingVentilation: Temperature increased by %d to %d", delta, _temperature);
}

void HeatingVentilation::decreaseTemperature(uint8_t delta) {
    if (_temperature >= delta) {
        _temperature -= delta;
    } else {
        _temperature = 0;
    }
    
    updateHeaterOutput();
    notifyCallback(HVAC_EVENT_TEMPERATURE_CHANGED);
    LOG_INFO("HeatingVentilation: Temperature decreased by %d to %d", delta, _temperature);
}

void HeatingVentilation::increaseFanSpeed(uint8_t delta) {
    if (_fanSpeed + delta <= 100) {
        _fanSpeed += delta;
    } else {
        _fanSpeed = 100;
    }
    
    updateFanOutput();
    notifyCallback(HVAC_EVENT_FAN_SPEED_CHANGED);
    LOG_INFO("HeatingVentilation: Fan speed increased by %d to %d", delta, _fanSpeed);
}

void HeatingVentilation::decreaseFanSpeed(uint8_t delta) {
    if (_fanSpeed >= delta) {
        _fanSpeed -= delta;
    } else {
        _fanSpeed = 0;
    }
    
    updateFanOutput();
    notifyCallback(HVAC_EVENT_FAN_SPEED_CHANGED);
    LOG_INFO("HeatingVentilation: Fan speed decreased by %d to %d", delta, _fanSpeed);
}

void HeatingVentilation::setBothLevels(uint8_t temperature, uint8_t fanSpeed) {
    bool tempChanged = false;
    bool speedChanged = false;
    
    // 限制在0-100范围内
    if (temperature > 100) {
        temperature = 100;
    }
    if (fanSpeed > 100) {
        fanSpeed = 100;
    }
    
    // 检查是否有变化
    if (_temperature != temperature) {
        _temperature = temperature;
        tempChanged = true;
    }
    
    if (_fanSpeed != fanSpeed) {
        _fanSpeed = fanSpeed;
        speedChanged = true;
    }
    
    // 更新输出
    updateHeaterOutput();
    updateFanOutput();
    
    // 通知回调函数
    if (tempChanged) {
        notifyCallback(HVAC_EVENT_TEMPERATURE_CHANGED);
    }
    if (speedChanged) {
        notifyCallback(HVAC_EVENT_FAN_SPEED_CHANGED);
    }
    
    LOG_INFO("HeatingVentilation: Both levels set - Temperature=%d, FanSpeed=%d", _temperature, _fanSpeed);
}

void HeatingVentilation::updateHeaterOutput() {
    if (_isPowerOn && _isHeaterOn) {
        // 计算PWM占空比（155-255对应0-100%）
        uint32_t dutyCycle = map(_temperature, 0, 100, 0,100);
        ledcWrite(HEATER_CHANNEL, dutyCycle);
    } else {
        ledcWrite(HEATER_CHANNEL, 0);
    }
}

void HeatingVentilation::updateFanOutput() {
    if (_isPowerOn && _isFanOn) {
        // 计算PWM占空比（155-255对应0-100%）
        uint32_t dutyCycle = map(_fanSpeed, 0, 100, 40, 140);
        ledcWrite(FAN_CHANNEL, dutyCycle);
    } else {
        ledcWrite(FAN_CHANNEL, 0);
    }
}

void HeatingVentilation::notifyCallback(HvacEvent event) {
    if (_callback != nullptr) {
        _callback(event, _temperature, _fanSpeed, _isHeaterOn, _isFanOn);
    }
}

