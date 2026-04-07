#include "Hardware/Light.h"
#include <Arduino.h>

// 构造函数：初始化引脚和默认状态
LightController::LightController(int pin1, int pin2,
                             LightColorMode mode,
                             int initBrightness) :
    Light1_PIN(pin1),
    Light2_PIN(pin2),
    Mode(mode),
    BrightnessPercent(initBrightness),
    isOn(false),
    isOn1(false),
    isOn2(false) {
    // 初始化PWM值（基于亮度百分比）
    PwmValue = mapBrightnessPercent(initBrightness);
    init(); // 初始化引脚
}

// 初始化Light引脚（仅配置硬件）
void LightController::init() {
    pinMode(Light1_PIN, OUTPUT);
    pinMode(Light2_PIN, OUTPUT);
    // 初始状态确保灯关闭
    digitalWrite(Light1_PIN, LOW);
    digitalWrite(Light2_PIN, LOW);
}

// 辅助函数：百分比转PWM值（0-100 → 0-256）
int LightController::mapBrightnessPercent(int percent) {
    percent = constrain(percent, 0, 100);
    return map(percent, 0, 100, 0, 256);
}

// 开灯：恢复上次保存的模式和亮度
void LightController::turnOn() {
    if (isOn) return; // 避免重复操作

    isOn = true;
    // 根据当前模式恢复灯的状态
    switch (Mode) {
        case MODE_Light1:
            isOn1 = true;
            isOn2 = false;
            analogWrite(Light1_PIN, PwmValue);
            analogWrite(Light2_PIN, 0);
            break;
        case MODE_Light2:
            isOn1 = false;
            isOn2 = true;
            analogWrite(Light1_PIN, 0);
            analogWrite(Light2_PIN, PwmValue);
            break;
        case MODE_BOTH:
            isOn1 = true;
            isOn2 = true;
            analogWrite(Light1_PIN, PwmValue);
            analogWrite(Light2_PIN, PwmValue);
            break;
    }
    if (onStatusChanged) {
        onStatusChanged(getCurrentStatusJson());
    }

}

// 关灯：仅关闭输出，保留模式和亮度参数
void LightController::turnOff() {
    if (!isOn) return; // 避免重复操作

    isOn = false;
    isOn1 = false;
    isOn2 = false;
    // 关闭输出但不修改模式和亮度
    analogWrite(Light1_PIN, 0);
    analogWrite(Light2_PIN, 0);
    if (onStatusChanged) {
        onStatusChanged(getCurrentStatusJson());
    }

}

// 切换模式：实时生效（灯关时仅更新参数）
void LightController::setColorMode(LightColorMode mode) {
    if (!isOn) return; // 灯关闭时不改变输出
    Mode = mode;
    // 灯开启时实时切换状态
    switch (mode) {
        case MODE_Light1:
            isOn1 = true;
            isOn2 = false;
            analogWrite(Light1_PIN, PwmValue);
            analogWrite(Light2_PIN, 0);
            break;
        case MODE_Light2:
            isOn1 = false;
            isOn2 = true;
            analogWrite(Light1_PIN, 0);
            analogWrite(Light2_PIN, PwmValue);
            break;
        case MODE_BOTH:
            isOn1 = true;
            isOn2 = true;
            analogWrite(Light1_PIN, PwmValue);
            analogWrite(Light2_PIN, PwmValue);
            break;
    }
    if (onStatusChanged) {
        onStatusChanged(getCurrentStatusJson());
    }

}

// 通过PWM值调节亮度（实时同步百分比）
void LightController::setBrightness(int brightness) {
    if (!isOn) return;
    PwmValue = constrain(brightness, 0, 256);
    BrightnessPercent = map(PwmValue, 0, 256, 0, 100);
    if (isOn1) analogWrite(Light1_PIN, PwmValue);
    if (isOn2) analogWrite(Light2_PIN, PwmValue);
}

// 通过百分比调节亮度（实时同步PWM值）
void LightController::setBrightnessPercent(int percent) {
    if (!isOn) return;
    BrightnessPercent = constrain(percent, 0, 100);
    PwmValue = mapBrightnessPercent(percent);
    if (isOn1) analogWrite(Light1_PIN, PwmValue);
    if (isOn2) analogWrite(Light2_PIN, PwmValue);
    if (onStatusChanged) {
        onStatusChanged(getCurrentStatusJson());
    }

}

// 获取当前PWM亮度值
int LightController::getCurrentBrightness() {
    return PwmValue;
}

// 获取当前亮度百分比
int LightController::getCurrentBrightnessPercent() {
    return BrightnessPercent;
}

// 获取总开关状态
bool LightController::isLightOn() {
    return isOn;
}

// 获取第一盏灯开关状态
bool LightController::isLight1On() {
    return isOn1;
}

// 获取第二盏灯开关状态
bool LightController::isLight2On() {
    return isOn2;
}

// 获取当前模式（关灯后仍返回上次模式）
LightColorMode LightController::getCurrentMode() {
    return Mode;
}

// 获取当前状态（JSON格式）
String LightController::getCurrentStatusJson() {
    StaticJsonDocument<200> doc;

    doc["isOn"] = isOn;
    doc["isOn1"] = isOn1;
    doc["isOn2"] = isOn2;
    doc["brightnessPercent"] = BrightnessPercent;
    doc["mode"] = Mode; // 直接存数字，前端可以再解析成对应模式

    String output;
    serializeJson(doc, output);
    return output;
}
