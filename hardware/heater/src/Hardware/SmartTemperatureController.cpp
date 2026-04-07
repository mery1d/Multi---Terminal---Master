// SmartTemperatureController.cpp - 智能温度控制器实现
#define LOG_MODULE_NAME   "SMART_TEMP"
#define LOG_MODULE_ENABLE LOG_MODULE_SMART_TEMP

#include <../include/Hardware/SmartTemperatureController.h>
#include <../include/Log/LogUtil.h>
#include <ArduinoJson.h>

SmartTemperatureController::SmartTemperatureController(HeatingVentilation* hvac, 
                                                       DHT11Sensor* environmentSensor, 
                                                       DHT11Sensor* stoveSensor)
    : _hvac(hvac),
      _environmentSensor(environmentSensor),
      _stoveSensor(stoveSensor),
      _currentMode(SMART_MODE_AUTO),
      _targetTemperature(AUTO_TEMP),
      _isPowerOn(false),
      _isAutoControl(true),
      _lastControlTime(0),
      _isHeating(false),
      _targetReached(false),
      _callback(nullptr) {
}

SmartTemperatureController::~SmartTemperatureController() {
    // 安全关闭所有输出
    if (_hvac != nullptr) {
        _hvac->setPower(false);
    }
}

void SmartTemperatureController::init() {
    if (_hvac == nullptr || _environmentSensor == nullptr || _stoveSensor == nullptr) {
        LOG_ERROR("智能温度控制器初始化失败：模块指针为空");
        return;
    }
    
    // 初始化加热通风模块
    _hvac->init();
    
    // 设置默认模式为AUTO模式
    setMode(SMART_MODE_AUTO);
    
    // 默认关闭电源，启用自动控制
    setPower(false);
    setAutoControl(true);
    
    LOG_INFO("智能温度控制器初始化完成，默认模式：AUTO，目标温度：%d°C，电源状态：关闭", _targetTemperature);
}

void SmartTemperatureController::setCallback(SmartTemperatureCallback callback) {
    _callback = callback;
}

void SmartTemperatureController::setMode(SmartTemperatureMode mode) {
    if (mode < SMART_MODE_ECO || mode > SMART_MODE_AUTO) {
        LOG_WARN("无效的模式：%d，使用默认AUTO模式", mode);
        mode = SMART_MODE_AUTO;
    }
    
    _currentMode = mode;
    
    // 根据模式设置目标温度
    switch (mode) {
        case SMART_MODE_ECO:
            _targetTemperature = ECO_TEMP;
            LOG_INFO("切换到ECO模式，目标温度：%d°C", _targetTemperature);
            break;
        case SMART_MODE_SLEEP:
            _targetTemperature = SLEEP_TEMP;
            LOG_INFO("切换到SLEEP模式，目标温度：%d°C", _targetTemperature);
            break;
        case SMART_MODE_HEAT:
            _targetTemperature = HEAT_TEMP;
            LOG_INFO("切换到HEAT模式，目标温度：%d°C", _targetTemperature);
            break;
        case SMART_MODE_AUTO:
            _targetTemperature = AUTO_TEMP;
            LOG_INFO("切换到AUTO模式，目标温度：%d°C", _targetTemperature);
            break;
    }
    
    // 重置目标达到标志
    _targetReached = false;
    
    // 通知回调函数
    notifyCallback(SMART_EVENT_MODE_CHANGED);
}

SmartTemperatureMode SmartTemperatureController::getMode() const {
    return _currentMode;
}

SmartTemperatureMode SmartTemperatureController::getCurrentMode() const {
    return _currentMode;
}

void SmartTemperatureController::setTargetTemperature(int temperature) {
    if (temperature < MIN_SAFE_TEMP || temperature > MAX_SAFE_TEMP) {
        LOG_WARN("目标温度 %d°C 超出安全范围 %d-%d°C，使用边界值", 
                 temperature, MIN_SAFE_TEMP, MAX_SAFE_TEMP);
        temperature = constrain(temperature, MIN_SAFE_TEMP, MAX_SAFE_TEMP);
    }
    
    _targetTemperature = temperature;
    _targetReached = false; // 重置目标达到标志
    
    LOG_INFO("手动设置目标温度：%d°C", _targetTemperature);
}

int SmartTemperatureController::getTargetTemperature() const {
    return _targetTemperature;
}

void SmartTemperatureController::setPower(bool on) {
    _isPowerOn = on;
    
    if (on) {
        _hvac->setPower(true);
        LOG_INFO("智能温度控制器电源开启");
        notifyCallback(SMART_EVENT_POWER_ON);
    } else {
        _hvac->setPower(false);
        _isHeating = false;
        _targetReached = false;
        LOG_INFO("智能温度控制器电源关闭");
        notifyCallback(SMART_EVENT_POWER_OFF);
    }
}

bool SmartTemperatureController::isPowerOn() const {
    return _isPowerOn;
}

void SmartTemperatureController::setAutoControl(bool autoMode) {
    _isAutoControl = autoMode;
    
    if (autoMode) {
        LOG_INFO("启用自动温度控制");
    } else {
        LOG_INFO("切换到手动控制模式");
    }
}

bool SmartTemperatureController::isAutoControlEnabled() const {
    return _isAutoControl;
}

void SmartTemperatureController::increaseTemperature(uint8_t delta) {
    int newTemp = _targetTemperature + delta;
    if (newTemp > MAX_SAFE_TEMP) {
        newTemp = MAX_SAFE_TEMP;
        LOG_INFO("目标温度已达到最大值：%d°C", MAX_SAFE_TEMP);
    }
    
    setTargetTemperature(newTemp);
}

void SmartTemperatureController::decreaseTemperature(uint8_t delta) {
    int newTemp = _targetTemperature - delta;
    if (newTemp < MIN_SAFE_TEMP) {
        newTemp = MIN_SAFE_TEMP;
        LOG_INFO("目标温度已达到最小值：%d°C", MIN_SAFE_TEMP);
    }
    
    setTargetTemperature(newTemp);
}

void SmartTemperatureController::manualHeatingOn() {
    if (_isAutoControl) {
        LOG_WARN("当前处于自动控制模式，无法手动控制加热");
        return;
    }
    
    _hvac->setHeater(true);
    LOG_INFO("手动开启加热");
}

void SmartTemperatureController::manualHeatingOff() {
    if (_isAutoControl) {
        LOG_WARN("当前处于自动控制模式，无法手动控制加热");
        return;
    }
    
    _hvac->setHeater(false);
    _isHeating = false;
    LOG_INFO("手动关闭加热");
}

void SmartTemperatureController::manualFanOn() {
    if (_isAutoControl) {
        LOG_WARN("当前处于自动控制模式，无法手动控制风机");
        return;
    }
    
    _hvac->setFan(true);
    LOG_INFO("手动开启风机");
}

void SmartTemperatureController::manualFanOff() {
    if (_isAutoControl) {
        LOG_WARN("当前处于自动控制模式，无法手动控制风机");
        return;
    }
    
    _hvac->setFan(false);
    LOG_INFO("手动关闭风机");
}

void SmartTemperatureController::loop() {
    if (!_isPowerOn || _hvac == nullptr) {
        return;
    }
    
    unsigned long currentTime = millis();
    
    // 检查控制间隔
    if (currentTime - _lastControlTime < CONTROL_INTERVAL) {
        return;
    }
    
    _lastControlTime = currentTime;
    
    // 更新传感器数据
    _environmentSensor->loop();
    _stoveSensor->loop();
    
    // 检查温度安全性
    checkTemperatureSafety();
    
    // 执行自动控制
    if (_isAutoControl) {
        performAutoControl();
    }
    
    // 更新加热状态
    updateHeatingState();
}

void SmartTemperatureController::performAutoControl() {
    int currentTemp = getAverageTemperature();
    
    // 检查传感器数据有效性
    if (currentTemp < 0) {
        LOG_WARN("传感器数据无效，无法执行自动控制");
        notifyCallback(SMART_EVENT_SENSOR_ERROR);
        return;
    }
    
    // 温度控制逻辑（滞后控制）
    if (currentTemp < (_targetTemperature - TEMPERATURE_HYSTERESIS)) {
        // 温度过低，开启加热
        _hvac->setHeater(true);
        _hvac->setFan(true); // 启动风机辅助加热
        _isHeating = true;
        _targetReached = false;
        
        LOG_INFO("温度过低(%d°C < %d°C)，开启加热", currentTemp, _targetTemperature);
        
    } else if (currentTemp > (_targetTemperature + TEMPERATURE_HYSTERESIS)) {
        // 温度过高，关闭加热
        _hvac->setHeater(false);
        _hvac->setFan(true); // 保持风机运行以降温
        _isHeating = false;
        
        LOG_INFO("温度过高(%d°C > %d°C)，关闭加热", currentTemp, _targetTemperature);
        
    } else {
        // 温度在目标范围内
        _hvac->setHeater(false);
        _hvac->setFan(false);
        _isHeating = false;
        
        if (!_targetReached) {
            _targetReached = true;
            LOG_INFO("达到目标温度：%d°C", currentTemp);
            notifyCallback(SMART_EVENT_TARGET_REACHED);
        }
    }
    
    // 根据模式调整风机速度
    uint8_t fanSpeed = 50; // 默认风速
    switch (_currentMode) {
        case SMART_MODE_ECO:
            fanSpeed = 30; // ECO模式低风速
            break;
        case SMART_MODE_SLEEP:
            fanSpeed = 20; // SLEEP模式最低风速
            break;
        case SMART_MODE_HEAT:
            fanSpeed = 60; // HEAT模式中等风速
            break;
        case SMART_MODE_AUTO:
            fanSpeed = 40; // AUTO模式中等偏低风速
            break;
    }
    
    _hvac->setFanSpeed(fanSpeed);
}

void SmartTemperatureController::updateHeatingState() {
    _isHeating = _hvac->isHeaterOn();
}

void SmartTemperatureController::checkTemperatureSafety() {
    int currentTemp = getAverageTemperature();
    
    if (currentTemp > MAX_SAFE_TEMP + 5) {
        LOG_ERROR("温度过高(%d°C)，执行紧急停止", currentTemp);
        emergencyStop();
        notifyCallback(SMART_EVENT_OVERHEAT_WARNING);
    }
}

int SmartTemperatureController::getEnvironmentTemperature() const {
    if (_environmentSensor == nullptr || !_environmentSensor->isValid()) {
        return -1; // 环境传感器无效
    }
    
    return (int)_environmentSensor->getTemperature();
}

int SmartTemperatureController::getStoveTemperature() const {
    if (_stoveSensor == nullptr || !_stoveSensor->isValid()) {
        return -1; // 炉子传感器无效
    }
    
    return (int)_stoveSensor->getTemperature();
}

int SmartTemperatureController::getAverageTemperature() const {
    int envTemp = getEnvironmentTemperature();
    int stoveTemp = getStoveTemperature();
    
    // 两个传感器都有效时取平均值
    if (envTemp != -1 && stoveTemp != -1) {
        return (envTemp + stoveTemp) / 2;
    }
    // 只使用有效的一个传感器
    else if (envTemp != -1) {
        return envTemp;
    }
    else if (stoveTemp != -1) {
        return stoveTemp;
    }
    // 两个都无效
    else {
        return -1;
    }
}

float SmartTemperatureController::getEnvironmentHumidity() const {
    if (_environmentSensor == nullptr || !_environmentSensor->isValid()) {
        return -1.0f; // 环境传感器无效
    }
    
    return _environmentSensor->getHumidity();
}

float SmartTemperatureController::getStoveHumidity() const {
    if (_stoveSensor == nullptr || !_stoveSensor->isValid()) {
        return -1.0f; // 炉子传感器无效
    }
    
    return _stoveSensor->getHumidity();
}

float SmartTemperatureController::getAverageHumidity() const {
    float envHumi = getEnvironmentHumidity();
    float stoveHumi = getStoveHumidity();
    
    // 两个传感器都有效时取平均值
    if (envHumi >= 0 && stoveHumi >= 0) {
        return (envHumi + stoveHumi) / 2.0f;
    }
    // 只使用有效的一个传感器
    else if (envHumi >= 0) {
        return envHumi;
    }
    else if (stoveHumi >= 0) {
        return stoveHumi;
    }
    // 两个都无效
    else {
        return -1.0f;
    }
}

int SmartTemperatureController::getTemperatureDifference() const {
    int envTemp = getEnvironmentTemperature();
    int stoveTemp = getStoveTemperature();
    
    if (envTemp == -1 || stoveTemp == -1) {
        return 0; // 数据无效时返回0
    }
    
    return envTemp - stoveTemp; // 正值表示环境比炉子热，负值相反
}

String SmartTemperatureController::getSensorStatus() const {
    bool envValid = (_environmentSensor != nullptr && _environmentSensor->isValid());
    bool stoveValid = (_stoveSensor != nullptr && _stoveSensor->isValid());
    
    String status = "环境传感器: ";
    status += envValid ? "正常" : "异常";
    status += ", 炉子传感器: ";
    status += stoveValid ? "正常" : "异常";
    
    if (envValid && stoveValid) {
        int envTemp = (int)_environmentSensor->getTemperature();
        int stoveTemp = (int)_stoveSensor->getTemperature();
        status += ", 温度差: " + String(envTemp - stoveTemp) + "°C";
    }
    
    return status;
}

bool SmartTemperatureController::isHeating() const {
    return _isHeating;
}

bool SmartTemperatureController::isTargetReached() const {
    return _targetReached;
}

void SmartTemperatureController::emergencyStop() {
    if (_hvac != nullptr) {
        _hvac->setPower(false);
    }
    
    _isHeating = false;
    _isPowerOn = false;
    _targetReached = false;
    
    LOG_INFO("智能温度控制器紧急停止");
}

String SmartTemperatureController::getStatusInfo() const {
    DynamicJsonDocument doc(512);
    
    doc["mode"] = (int)_currentMode;
    doc["power"] = _isPowerOn;
    doc["autoControl"] = _isAutoControl;
    doc["targetTemp"] = _targetTemperature;
    doc["currentTemp"] = getAverageTemperature();
    doc["humidity"] = getAverageHumidity();
    doc["isHeating"] = _isHeating;
    doc["targetReached"] = _targetReached;
    
    String jsonString;
    serializeJson(doc, jsonString);
    return jsonString;
}

void SmartTemperatureController::adjustTargetTemperature(int delta) {
    int newTemp = _targetTemperature + delta;
    
    // 确保温度在安全范围内
    if (newTemp < MIN_SAFE_TEMP) {
        newTemp = MIN_SAFE_TEMP;
        LOG_INFO("目标温度已达到最小值：%d°C", MIN_SAFE_TEMP);
    } else if (newTemp > MAX_SAFE_TEMP) {
        newTemp = MAX_SAFE_TEMP;
        LOG_INFO("目标温度已达到最大值：%d°C", MAX_SAFE_TEMP);
    }
    
    setTargetTemperature(newTemp);
    LOG_INFO("温度调整 %+d°C，新目标温度：%d°C", delta, _targetTemperature);
}

void SmartTemperatureController::resetToDefaults() {
    LOG_INFO("重置智能温度控制器到默认设置");
    
    // 重置模式为AUTO
    setMode(SMART_MODE_AUTO);
    
    // 重置目标温度为默认值
    _targetTemperature = AUTO_TEMP;
    _targetReached = false;
    
    // 重置控制状态
    setAutoControl(true);
    
    // 重置加热状态
    _isHeating = false;
    
    LOG_INFO("重置完成：模式=AUTO，目标温度=%d°C", _targetTemperature);
    
    // 通知回调函数
    notifyCallback(SMART_EVENT_MODE_CHANGED);
}

void SmartTemperatureController::powerOn() {
    setPower(true);
}

void SmartTemperatureController::powerOff() {
    setPower(false);
}

void SmartTemperatureController::notifyCallback(SmartTemperatureEvent event) {
    if (_callback != nullptr) {
        _callback(event, getAverageTemperature(), _targetTemperature, _isHeating, _hvac->isFanOn());
    }
}