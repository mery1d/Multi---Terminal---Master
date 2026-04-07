#define LOG_MODULE_NAME   "PIR"
#define LOG_MODULE_ENABLE LOG_MODULE_PIR
#define LOG_MODULE_DISABLE 0  


#include "../../include/Hardware/PirSensor.h"
#include "../../include/Log/LogUtil.h"

PirSensor::PirSensor(uint8_t pin, uint16_t debounceMs)
    : _pin(pin),
      _debounceMs(debounceMs),
      _currentLevel(LOW),
      _previousLevel(-1),
      _levelChanged(false),
      _lastChangeTime(0),
      _event(PirEvent::NONE) {
}

void PirSensor::begin() {
    pinMode(_pin, INPUT);

    _currentLevel  = digitalRead(_pin);
    _previousLevel = _currentLevel;

    LOG_INFO("PIR Init | Pin=%d | Level=%s",
             _pin,
             (_currentLevel == HIGH) ? "HIGH" : "LOW");
}

void PirSensor::loop() {
    _levelChanged = false;
    _event = PirEvent::NONE;

    int readLevel = digitalRead(_pin);
    unsigned long now = millis();

    if (readLevel != _previousLevel) {
        if (now - _lastChangeTime >= _debounceMs) {

            _previousLevel = readLevel;
            _currentLevel  = readLevel;
            _levelChanged  = true;
            _lastChangeTime = now;

            if (readLevel == HIGH) {
                triggerEvent(PirEvent::ENTER);
            } else {
                triggerEvent(PirEvent::LEAVE);
            }
        }
    }
}

void PirSensor::triggerEvent(PirEvent event) {
    _event = event;

    switch (event) {
        case PirEvent::ENTER:
            LOG_INFO("%lu ms | PIR ENTER", millis());
            if (_onMotionCb) _onMotionCb();
            break;

        case PirEvent::LEAVE:
            LOG_INFO("%lu ms | PIR LEAVE", millis());
            if (_onLeaveCb) _onLeaveCb();
            break;

        default:
            break;
    }
}

// ===== 回调注册 =====
void PirSensor::onMotion(std::function<void()> cb) {
    _onMotionCb = cb;
}

void PirSensor::onLeave(std::function<void()> cb) {
    _onLeaveCb = cb;
}

// ===== 查询接口 =====
bool PirSensor::isLevelChanged() const {
    return _levelChanged;
}

int PirSensor::getLevel() const {
    return _currentLevel;
}

PirEvent PirSensor::getEvent() const {
    return _event;
}

