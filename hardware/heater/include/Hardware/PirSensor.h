#ifndef PIR_SENSOR_H
#define PIR_SENSOR_H

#include <Arduino.h>
#include <functional>

enum class PirEvent {
    NONE,
    ENTER,
    LEAVE
};

class PirSensor {
public:
    explicit PirSensor(uint8_t pin, uint16_t debounceMs = 5);

    void begin();
    void loop();

    // ===== 轮询接口（保留）=====
    bool isLevelChanged() const;
    int  getLevel() const;
    PirEvent getEvent() const;

    // ===== 回调接口（新增）=====
    void onMotion(std::function<void()> cb);  // ENTER
    void onLeave (std::function<void()> cb);  // LEAVE

private:
    void triggerEvent(PirEvent event);

private:
    uint8_t  _pin;
    uint16_t _debounceMs;

    int _currentLevel;
    int _previousLevel;
    bool _levelChanged;

    unsigned long _lastChangeTime;

    PirEvent _event;

    std::function<void()> _onMotionCb;
    std::function<void()> _onLeaveCb;
};

#endif // PIR_SENSOR_H
