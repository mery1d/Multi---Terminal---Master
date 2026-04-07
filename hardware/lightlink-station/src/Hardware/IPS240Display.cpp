#include <Arduino.h>
#include <TFT_eSPI.h>
#include "Hardware/IPS240Display.h"
#include "Log/LogUtil.h"

IPS240Display::IPS240Display(int normalBright,
                             unsigned long dimTimeMs,
                             unsigned long offTimeMs) : normalBrightness(normalBright),
                                                        dimTime(dimTimeMs),
                                                        offTime(offTimeMs),
                                                        isScreenOn(true),
                                                        isDimmed(false),
                                                        lastOperationTime(0),
                                                        currentLightMode(3),
                                                        brightness(normalBright) {
    pinMode(backlightPin, OUTPUT);
    calculateDimmedBrightness();
    tft.init();
    tft.setRotation(0);
}

IPS240Display::~IPS240Display() {
    digitalWrite(backlightPin, LOW);
}

void IPS240Display::updateText(const String &text) {
    // 设置黑色背景
    tft.fillScreen(TFT_BLACK);

    // 设置文字颜色为白色（前景白，背景黑）
    tft.setTextColor(TFT_WHITE, TFT_BLACK);

    tft.setTextSize(2);
    tft.setCursor(10, 100);

    // 打印文字
    tft.print(text);
}

void IPS240Display::calculateDimmedBrightness() {
    // 低亮值为正常亮度的一半(但不低于10%)
    dimmedBrightness = max(10, normalBrightness / 2);
}

void IPS240Display::setDimTime(unsigned long ms) {
    // 确保低亮时间小于熄灭时间
    dimTime = min(ms, offTime - 1000);
}

void IPS240Display::setOffTime(unsigned long ms) {
    // 确保熄灭时间大于低亮时间
    offTime = max(ms, dimTime + 1000);
}

void IPS240Display::initDisplay() {
    tft.fillScreen(TFT_BACKGROUND);

    // 绘制初始界面元素
    tft.setTextColor(TFT_DARK_TEXT);
    tft.setTextSize(2);
    tft.setCursor(TIME_X, TIME_Y);
    tft.print("00:00:00");
    tft.setCursor(DATE_X, DATE_Y);
    tft.print("0-0-0");

    // 绘制温度和天气卡片
    tft.fillRoundRect(TEMP_AREA_X, TEMP_AREA_Y, TEMP_AREA_WIDTH, TEMP_AREA_HEIGHT, 5, TFT_LIGHT_BLUE);
    tft.fillRoundRect(WEATHER_AREA_X, WEATHER_AREA_Y, WEATHER_AREA_WIDTH, WEATHER_AREA_HEIGHT, 5, TFT_LIGHT_BLUE);

    // 绘制卡片标签
    tft.setTextColor(TFT_LIGHT_TEXT);
    tft.setTextSize(1);
    tft.setCursor(TEMP_AREA_X + 50, TEMP_AREA_Y + 5);
    tft.print("LOC");
    tft.setCursor(WEATHER_AREA_X + 50, WEATHER_AREA_Y + 5);
    tft.print("NET");

    // 绘制图标
    drawThermometerIcon(TEMP_AREA_X + 10, TEMP_AREA_Y + 6);
    drawCloudIcon(WEATHER_AREA_X + 10, WEATHER_AREA_Y + 12);

    // 绘制湿度和天气状况
    tft.setTextColor(TFT_DARK_TEXT);
    tft.setTextSize(2);
    tft.setCursor(HUMIDITY_AREA_X + 30, HUMIDITY_AREA_Y + 10);
    tft.print("0%");
    tft.setCursor(CONDITION_AREA_X + 30, CONDITION_AREA_Y + 10);
    tft.print("P.CLY");
    drawDropletIcon(HUMIDITY_AREA_X, HUMIDITY_AREA_Y + 10);

    // 绘制灯光控制区域
    tft.setTextColor(TFT_DARK_TEXT);
    tft.setTextSize(2);
    tft.setCursor(LIGHT_SWITCH_AREA_X, LIGHT_SWITCH_AREA_Y);
    tft.print("LIGHT");
    tft.setCursor(LIGHT_SWITCH_AREA_X + 160, LIGHT_SWITCH_AREA_Y);
    tft.print("ON");

    // 绘制亮度条
    tft.fillRect(BRIGHTNESS_BAR_X, BRIGHTNESS_BAR_Y, BRIGHTNESS_BAR_WIDTH, BRIGHTNESS_BAR_HEIGHT, TFT_LIGHT_GRAY);
    int initBarWidth = map(normalBrightness, 0, 100, 0, BRIGHTNESS_BAR_WIDTH);
    tft.fillRect(BRIGHTNESS_BAR_X, BRIGHTNESS_BAR_Y, initBarWidth, BRIGHTNESS_BAR_HEIGHT, TFT_LIGHT_BLUE);
    tft.setTextColor(TFT_LIGHT_TEXT);
    tft.setTextSize(2);
    tft.setCursor(BRIGHTNESS_TEXT_X, BRIGHTNESS_TEXT_Y);
    tft.print(normalBrightness);

    // 绘制模式按钮
    tft.fillRoundRect(20, MODE_BUTTONS_Y, MODE_BUTTONS_WIDTH, MODE_BUTTONS_HEIGHT, 5, TFT_LIGHT_GRAY);
    tft.fillRoundRect(90, MODE_BUTTONS_Y, MODE_BUTTONS_WIDTH, MODE_BUTTONS_HEIGHT, 5, TFT_LIGHT_BLUE);
    tft.fillRoundRect(160, MODE_BUTTONS_Y, MODE_BUTTONS_WIDTH, MODE_BUTTONS_HEIGHT, 5, TFT_LIGHT_GRAY);
    tft.setTextColor(TFT_DARK_TEXT);
    tft.setTextSize(2);
    tft.setCursor(45, MODE_BUTTONS_Y + 7);
    tft.print("D");
    tft.setCursor(115, MODE_BUTTONS_Y + 7);
    tft.print("R");
    tft.setCursor(185, MODE_BUTTONS_Y + 7);
    tft.print("H");

    // 初始化显示数据
    updateTemperature(0);
    updateWeatherTemperature(0);
    updateHumidity(0);
    updateLightStatus(false);
    updateLightBrightness(0);
    updateLightMode(4);
    tft.drawFastHLine(20, 130, 200, TFT_BLUE);
    tft.drawFastHLine(20, 131, 200, TFT_BLUE);
    updateWifiStatus(0);
    setBrightness(normalBrightness);
}

void IPS240Display::resetInactivityTimer() {
    lastOperationTime = millis();

    // 唤醒屏幕逻辑
    if (!isScreenOn) {
        setBrightness(preBrightness);
        isScreenOn = true;
        isDimmed = false;
        LOG_INFO("屏幕唤醒，亮度恢复至%d%%", brightness);
    } else if (isDimmed) {
        // 从低亮恢复正常亮度
        setBrightness(brightness);
        isDimmed = false;
        LOG_INFO("屏幕唤醒，亮度从低亮恢复至%d%%", brightness);
    }
}

void IPS240Display::Screen_Loop() {
    checkAutoDimAndOff();

    unsigned long now = millis();
    if (now - lastWifiIconUpdate >= 3000) {
        // 每秒更新一次 WiFi
        int wifiLevel = 0; // 默认断开
        if (WiFi.status() == WL_CONNECTED) {
            long rssi = WiFi.RSSI();
            if (rssi > -70) wifiLevel = 3; // 满格
            else if (rssi > -80) wifiLevel = 2; // 两格
            else wifiLevel = 1; // 一格
        }
        updateWifiStatus(wifiLevel);
        lastWifiIconUpdate = now;
    }
}

void IPS240Display::checkAutoDimAndOff() {
    if (!isScreenOn) return;

    unsigned long currentTime = millis();
    unsigned long elapsed = currentTime - lastOperationTime;

    // 检查是否需要熄灭屏幕
    if (elapsed >= offTime) {
        preBrightness = brightness;
        setBrightness(0);
        isScreenOn = false;
        isDimmed = false;
        LOG_INFO("屏幕超时熄灭 (%.1f分钟)", offTime / 60000.0);
        return;
    }

    // 检查是否需要低亮处理
    if (elapsed >= dimTime && !isDimmed) {
        // 如果当前亮度已经低于低亮阈值，保持不变
        if (brightness <= dimmedBrightness) {
            isDimmed = true;
            LOG_INFO("屏幕已处于低亮度，保持当前亮度");
        } else {
            setBrightness(dimmedBrightness);
            isDimmed = true;
            LOG_INFO("屏幕超时低亮，亮度降至%d%% (%.1f分钟)", dimmedBrightness, dimTime / 60000.0);
        }
    }
}

void IPS240Display::updateDate(const String &dateStr) {
    tft.fillRect(DATE_X, DATE_Y, 60, 20, TFT_BACKGROUND);
    tft.setTextColor(TFT_DARK_TEXT);
    tft.setTextSize(2);
    tft.setCursor(DATE_X, DATE_Y);
    tft.print(dateStr);
}

void IPS240Display::updateTime(const String &timeStr) {
    tft.fillRect(TIME_X, TIME_Y, 100, 20, TFT_BACKGROUND);
    tft.setTextColor(TFT_DARK_TEXT);
    tft.setTextSize(2);
    tft.setCursor(TIME_X, TIME_Y);
    tft.print(timeStr);
}

void IPS240Display::updateTemperature(float temp) {
    tft.fillRect(TEMP_AREA_X + 40, TEMP_AREA_Y + 25, 50, 25, TFT_LIGHT_BLUE);
    tft.setTextColor(TFT_LIGHT_TEXT);
    tft.setTextSize(2);
    tft.setCursor(TEMP_AREA_X + 40, TEMP_AREA_Y + 25);
    tft.print(temp, 0);
    tft.print("C");
}

void IPS240Display::updateHumidity(float humi) {
    tft.fillRect(HUMIDITY_AREA_X + 20, HUMIDITY_AREA_Y + 5, 50, 20, TFT_BACKGROUND);
    tft.setTextColor(TFT_DARK_TEXT);
    tft.setTextSize(2);
    tft.setCursor(HUMIDITY_AREA_X + 20, HUMIDITY_AREA_Y + 10);
    tft.print(humi, 0);
    tft.print("%");
}

void IPS240Display::updateWeatherTemperature(float temp) {
    tft.fillRect(WEATHER_AREA_X + 40, WEATHER_AREA_Y + 25, 50, 25, TFT_LIGHT_BLUE);
    tft.setTextColor(TFT_LIGHT_TEXT);
    tft.setTextSize(2);
    tft.setCursor(WEATHER_AREA_X + 40, WEATHER_AREA_Y + 25);
    tft.print(temp, 0);
    tft.print("C");
}

void IPS240Display::updateWeatherCondition(String &condition) {
    tft.fillRect(CONDITION_AREA_X + 30, CONDITION_AREA_Y + 5, 60, 20, TFT_BACKGROUND);
    tft.setTextColor(TFT_DARK_TEXT);
    tft.setTextSize(2);
    tft.setCursor(CONDITION_AREA_X + 30, CONDITION_AREA_Y + 10);
    tft.print(condition);
}

void IPS240Display::updateLightStatus(bool on) {
    tft.fillRect(LIGHT_SWITCH_AREA_X + 160, LIGHT_SWITCH_AREA_Y, 40, 15, TFT_BACKGROUND);
    tft.setTextColor(TFT_DARK_TEXT);
    tft.setTextSize(2);
    tft.setCursor(LIGHT_SWITCH_AREA_X + 160, LIGHT_SWITCH_AREA_Y);
    tft.print(on ? "ON" : "OFF");
    this->resetInactivityTimer();
}

void IPS240Display::updateLightBrightness(int brightness) {
    int barWidth = map(brightness, 0, 100, 0, BRIGHTNESS_BAR_WIDTH);
    tft.fillRect(BRIGHTNESS_BAR_X, BRIGHTNESS_BAR_Y, BRIGHTNESS_BAR_WIDTH, BRIGHTNESS_BAR_HEIGHT, TFT_LIGHT_GRAY);
    tft.fillRect(BRIGHTNESS_BAR_X, BRIGHTNESS_BAR_Y, barWidth, BRIGHTNESS_BAR_HEIGHT, TFT_LIGHT_BLUE);
    tft.fillRect(BRIGHTNESS_TEXT_X, BRIGHTNESS_TEXT_Y, 40, 20, TFT_BACKGROUND);
    tft.setTextColor(TFT_DARK_TEXT);
    tft.setTextSize(2);
    tft.setCursor(BRIGHTNESS_TEXT_X, BRIGHTNESS_TEXT_Y);
    tft.print(brightness);
    resetInactivityTimer();
}

void IPS240Display::updateLightMode(int mode) {
    currentLightMode = mode;
    tft.fillRoundRect(20, MODE_BUTTONS_Y, MODE_BUTTONS_WIDTH, MODE_BUTTONS_HEIGHT, 5, TFT_LIGHT_GRAY);
    tft.fillRoundRect(90, MODE_BUTTONS_Y, MODE_BUTTONS_WIDTH, MODE_BUTTONS_HEIGHT, 5, TFT_LIGHT_GRAY);
    tft.fillRoundRect(160, MODE_BUTTONS_Y, MODE_BUTTONS_WIDTH, MODE_BUTTONS_HEIGHT, 5, TFT_LIGHT_GRAY);

    if (mode == 1) {
        tft.fillRoundRect(20, MODE_BUTTONS_Y, MODE_BUTTONS_WIDTH, MODE_BUTTONS_HEIGHT, 5, TFT_LIGHT_BLUE);
    } else if (mode == 2) {
        tft.fillRoundRect(90, MODE_BUTTONS_Y, MODE_BUTTONS_WIDTH, MODE_BUTTONS_HEIGHT, 5, TFT_LIGHT_BLUE);
    } else if (mode == 3) {
        tft.fillRoundRect(160, MODE_BUTTONS_Y, MODE_BUTTONS_WIDTH, MODE_BUTTONS_HEIGHT, 5, TFT_LIGHT_BLUE);
    }

    tft.setTextColor(TFT_DARK_TEXT);
    tft.setTextSize(2);
    tft.setCursor(45, MODE_BUTTONS_Y + 7);
    tft.print("D");
    tft.setCursor(115, MODE_BUTTONS_Y + 7);
    tft.print("R");
    tft.setCursor(185, MODE_BUTTONS_Y + 7);
    tft.print("H");
    this->resetInactivityTimer();
}

// 内部用：绘制粗线
void IPS240Display::drawThickLine(int x0, int y0, int x1, int y1, int thickness, uint16_t color) {
    float angle = atan2(y1 - y0, x1 - x0);
    float dx = sin(angle) * (thickness / 2.0);
    float dy = cos(angle) * (thickness / 2.0);

    int x0a = x0 + dx;
    int y0a = y0 - dy;
    int x0b = x0 - dx;
    int y0b = y0 + dy;

    int x1a = x1 + dx;
    int y1a = y1 - dy;
    int x1b = x1 - dx;
    int y1b = y1 + dy;

    tft.fillTriangle(x0a, y0a, x1a, y1a, x0b, y0b, color);
    tft.fillTriangle(x1a, y1a, x1b, y1b, x0b, y0b, color);
}

// 更新 WiFi 图标
void IPS240Display::updateWifiStatus(int status, int size) {
    // 擦除旧图标
    tft.fillRect(WIFI_X - size - 2, WIFI_Y - size - 2, size * 2 + 4, size * 2 + 4, TFT_BACKGROUND);

    int centerX = WIFI_X;
    int centerY = WIFI_Y;

    // 底部圆点（固定显示）
    tft.fillCircle(centerX, centerY, 2, TFT_BLACK);

    // 根据状态决定圆弧层数
    int layers = 0;
    if (status == 2) layers = 1;
    else if (status == 3 || status == 0) layers = 2;

    for (int i = 1; i <= layers; i++) {
        int r = size * i / 3;
        for (int angle = -60; angle <= 60; angle++) {
            float rad = angle * 3.14159 / 180.0;
            int px = centerX + sin(rad) * r;
            int py = centerY - cos(rad) * r;
            tft.fillCircle(px, py, 1, TFT_BLACK);
        }
    }

    // 断网状态绘制红色斜线
    if (status == 0) {
        int offset = size / 2;
        drawThickLine(centerX - offset, centerY + offset - 10,
                      centerX + offset + 3, centerY - offset - 3,
                      2, TFT_RED);
    }
}

void IPS240Display::drawThermometerIcon(int x, int y) {
    const int width = 10;
    const int height = 24;
    const int bulbRadius = 6;
    const int mercuryWidth = 4;

    for (int r = bulbRadius; r > 0; r--) {
        uint16_t color = (r > bulbRadius - 2) ? TFT_RED : TFT_LIGHT_TEXT;
        tft.fillCircle(x + width / 2, y + height + bulbRadius, r, color);
    }
    tft.drawCircle(x + width / 2, y + height + bulbRadius, bulbRadius, TFT_DARK_TEXT);
    tft.fillRoundRect(x, y, width, height, 3, TFT_WHITE);
    tft.drawRoundRect(x, y, width, height, 3, TFT_DARK_TEXT);
    tft.drawFastVLine(x + 1, y + 2, height - 4, TFT_WHITE);
    int mercuryHeight = height * 0.5;
    tft.fillRoundRect(x + (width - mercuryWidth) / 2,
                      y + height - mercuryHeight,
                      mercuryWidth,
                      mercuryHeight,
                      1, TFT_RED);
    for (int i = 0; i < 4; i++) {
        int markY = y + height - (i * height / 4);
        tft.drawFastHLine(x + width + 2, markY, 3, TFT_DARK_TEXT);
    }
}

void IPS240Display::drawCloudIcon(int x, int y) {
    const uint16_t CLOUD_COLOR = TFT_WHITE;
    const uint16_t BORDER_COLOR = TFT_BLACK;
    tft.fillCircle(x + 8, y + 8, 7, CLOUD_COLOR);
    tft.fillCircle(x + 18, y + 8, 7, CLOUD_COLOR);
    tft.fillCircle(x + 13, y + 12, 7, CLOUD_COLOR);
    tft.drawCircle(x + 8, y + 8, 7, BORDER_COLOR);
    tft.drawCircle(x + 18, y + 8, 7, BORDER_COLOR);
    tft.drawCircle(x + 13, y + 12, 7, BORDER_COLOR);
}

void IPS240Display::drawDropletIcon(int x, int y) {
    const int centerX = x + 6;
    const int centerY = y + 6;
    const int radius = 5;
    const int stemWidth = 3;
    const int stemHeight = 9;
    tft.fillCircle(centerX, centerY, radius, TFT_LIGHT_BLUE);
    tft.drawCircle(centerX, centerY, radius, TFT_DARK_TEXT);
    tft.fillRect(centerX - stemWidth / 2, centerY, stemWidth, stemHeight, TFT_LIGHT_BLUE);
    tft.fillCircle(centerX, centerY + stemHeight, stemWidth / 2, TFT_LIGHT_BLUE);
}

void IPS240Display::drawBrightnessIcon(int x, int y) {
    tft.fillCircle(x + 5, y + 5, 5, TFT_LIGHT_BLUE);
    for (int i = 0; i < 4; i++) {
        tft.drawLine(x + 5, y + 5,
                     x + 5 + 8 * cos(i * PI / 2),
                     y + 5 + 8 * sin(i * PI / 2),
                     TFT_DARK_TEXT);
    }
}

void IPS240Display::setBrightness(uint8_t value) {
    brightness = constrain(value, 0, 100);
    if (brightness == 0) {
        isScreenOn = false;
        isDimmed = false;
    } else {
        isScreenOn = true;
        isDimmed = (brightness < 50);
        if (brightness > normalBrightness) {
            normalBrightness = brightness;
            calculateDimmedBrightness(); // 重新计算低亮值
        }
    }

    uint16_t pwmValue = (brightness * 256) / 100;
    analogWrite(backlightPin, pwmValue);
    LOG_DEBUG("屏幕亮度已设置为: %d%%", brightness);
    if (onStatusChanged) {
        LOG_INFO("回调函数被调用")
        onStatusChanged(getScreenInfoJson());
    }
    // resetInactivityTimer();
}

int IPS240Display::getNormalBrightness() {
    return normalBrightness;
}

bool IPS240Display::isScreenActive() {
    return isScreenOn;
}

// 在 IPS240Display.cpp 中添加以下代码（对应头文件需声明）
unsigned long IPS240Display::getDimTime() {
    return this->dimTime; // 返回低亮延迟时间（毫秒）
}

unsigned long IPS240Display::getOffTime() {
    return this->offTime; // 返回熄灭延迟时间（毫秒）
}

String IPS240Display::getScreenInfoJson() {
    // 定义JSON文档（大小256字节，与上报逻辑一致，避免内存溢出）
    StaticJsonDocument<256> doc;
    //填充JSON字段（与reportScreenStatus上报字段完全匹配）
    doc["brightness"] = this->brightness; // 正常亮度基准
    doc["is_screen_active"] = this->isScreenActive(); // 屏幕是否激活
    doc["dim_time_s"] = this->getDimTime() / 1000; // 低亮延迟（转换为秒）
    doc["off_time_s"] = this->getOffTime() / 1000; // 熄灭延迟（转换为秒）
    doc["ts"] = millis() / 1000; // 时间戳（秒级，与上报一致）

    // 序列化JSON为字符串
    String jsonStr;
    serializeJson(doc, jsonStr);
    return jsonStr;
}
