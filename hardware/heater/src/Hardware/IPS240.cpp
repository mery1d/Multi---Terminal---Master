

// IPS240.cpp - IPS240 屏幕类实现
#define LOG_MODULE_NAME   "IPS"
#define LOG_MODULE_ENABLE LOG_MODULE_IPS


#include <Arduino.h>
#include <TFT_eSPI.h>
#include "../../include/Hardware/IPS240.h"
#include "../../include/Log/LogUtil.h"
#include <WiFi.h>  // ESP32 原生 WiFi 库核心头文件


IPS240::IPS240(int normalBright,
               unsigned long dimTimeMs,
               unsigned long offTimeMs)
    : normalBrightness(normalBright),
      dimTime(dimTimeMs),
      offTime(offTimeMs),
      isScreenOn(true),
      isDimmed(false),
      lastOperationTime(0),
      currentSTOVEMode(1),
      preBrightness(0),
      currentSTOVEStatus(false),
      currentSTOVEtemperature(60),
      currentTemperature(0),
      currentHumidity(0),
      currentWeatherTemperature(0),
      currentWeatherCondition("P.CLY"),
      currentDate("0-0-0"),
      currentTime("00:00:00"),
      currentWifiStatus(0),
      isFullScreenText(false)
{
    brightness = normalBright;
    calculateDimmedBrightness();
    pinMode(backSTOVEPin, OUTPUT);
}


IPS240::~IPS240() {
    digitalWrite(backSTOVEPin, LOW);
}

void IPS240::updateText(const String &text) {
    // 保持兼容性，调用新的全屏文本显示方法
    showFullScreenText(text);
}

// 内部用：绘制粗线
void IPS240::drawThickLine(int x0, int y0, int x1, int y1, int thickness, uint16_t color) {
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

void IPS240::showMainScreen() {
    // 设置当前显示主界面状态
    isFullScreenText = false;
    
    // 重新绘制所有初始元素和图标
    drawAllIcons();
    
    // 恢复之前保存的界面状态
    // 1. 更新炉子开关状态
    updateSTOVEStatus(currentSTOVEStatus);
    
    // 2. 更新炉子温度显示（实际温度和预设温度）
    updateSTOVEtemperature(currentSTOVEtemperature, 22); // 默认预设温度22度
    
    // 3. 更新模式按钮
    updateSTOVEMode(currentSTOVEMode);
    
    // 4. 更新本地温度
    updateTemperature(currentTemperature);
    
    // 5. 更新湿度
    updateHumidity(currentHumidity);
    
    // 6. 更新网络天气温度
    updateWeatherTemperature(currentWeatherTemperature);
    
    // 7. 更新天气状况
    updateWeatherCondition(currentWeatherCondition);
    
    // 8. 更新日期
    updateDate(currentDate);
    
    // 9. 更新时间
    updateTime(currentTime);
    
    // 10. 更新WiFi状态
    updateWifiStatus(currentWifiStatus);
    
    LOG_INFO("主界面已重新绘制");
}

void IPS240::showFullScreenText(const String &text, uint16_t textColor, uint16_t bgColor, int textSize) {
    // 设置当前显示全屏文本状态
    isFullScreenText = true;
    
    // 清除整个屏幕并设置背景色
    tft.fillScreen(bgColor);
    
    // 设置文本颜色和大小
    tft.setTextColor(textColor);
    tft.setTextSize(textSize);
    
    // 计算文本位置以居中显示
    int16_t x = tft.textWidth(text) / 2;
    int16_t y = tft.fontHeight(textSize) / 2;
    
    // 绘制文本
    tft.setCursor(TFT_WIDTH / 2 - x, TFT_HEIGHT / 2 - y);
    tft.print(text);
    
    // 重置无操作计时器
    resetInactivityTimer();
}

void IPS240::calculateDimmedBrightness() {
    // 低亮值为正常亮度的一半(但不低于10%)
    dimmedBrightness = max(10, normalBrightness / 2);
}

void IPS240::setDimTime(unsigned long ms) {
    // 确保低亮时间小于熄灭时间
    dimTime = min(ms, offTime - 1000);
}

void IPS240::setOffTime(unsigned long ms) {
    // 确保熄灭时间大于低亮时间
    offTime = max(ms, dimTime + 1000);
}

void IPS240::drawAllIcons() {
    tft.fillScreen(TFT_BACKGROUND);

    // 绘制初始界面元素
    tft.setTextColor(TFT_DARK_TEXT);
    tft.setTextSize(2);
    tft.setCursor(TIME_X, TIME_Y);
    tft.print("00:00:00");
    tft.setCursor(DATE_X, DATE_Y);
    tft.print("0-0-0");

    // 绘制温度和天气卡片
    tft.fillRoundRect(TEMP_AREA_X, TEMP_AREA_Y, TEMP_AREA_WIDTH, TEMP_AREA_HEIGHT, 5, TFT_STOVE_BLUE);
    tft.fillRoundRect(WEATHER_AREA_X, WEATHER_AREA_Y, WEATHER_AREA_WIDTH, WEATHER_AREA_HEIGHT, 5, TFT_STOVE_BLUE);

    // 绘制卡片标签
    tft.setTextColor(TFT_STOVE_TEXT);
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
    tft.setCursor(STOVE_SWITCH_AREA_X, STOVE_SWITCH_AREA_Y);
    tft.print("STOVE");
    tft.setCursor(STOVE_SWITCH_AREA_X + 160, STOVE_SWITCH_AREA_Y);
    tft.print("ON");

    // 绘制炉子温度条（原：亮度条）
    tft.fillRect(TEMP_BAR_X, TEMP_BAR_Y, TEMP_BAR_WIDTH, TEMP_BAR_HEIGHT, TFT_STOVE_GRAY);
    int initBarWidth = map(normalBrightness, 0, 100, 0, TEMP_BAR_WIDTH); // 按正常亮度映射温度条宽度（保持原逻辑）
    tft.fillRect(TEMP_BAR_X, TEMP_BAR_Y, initBarWidth, TEMP_BAR_HEIGHT, TFT_STOVE_BLUE);
    tft.setTextColor(TFT_STOVE_TEXT);
    tft.setTextSize(2);
    tft.setCursor(TEMP_TEXT_X, TEMP_TEXT_Y); // 温度数值光标位置（沿用原坐标定义）
    tft.print(normalBrightness);

    // 绘制炉子模式按钮（四个模式：ECO/SLEEP/HEAT/AUTO）
    // 计算4个按钮的布局位置
    const int fourButtonWidth = 50;  // 调整按钮宽度适应4个按钮
    const int fourButtonGap = 10;    // 按钮间距
    const int totalFourButtonsWidth = fourButtonWidth * 4 + fourButtonGap * 3; // 4个按钮+3个间隔
    const int firstFourButtonX = (240 - totalFourButtonsWidth) / 2; // 居中显示
    
    // 绘制4个模式按钮
    tft.fillRoundRect(firstFourButtonX, MODE_BUTTONS_Y, fourButtonWidth, MODE_BUTTONS_HEIGHT, 5, TFT_STOVE_GRAY);
    tft.fillRoundRect(firstFourButtonX + fourButtonWidth + fourButtonGap, MODE_BUTTONS_Y, fourButtonWidth, MODE_BUTTONS_HEIGHT, 5, TFT_STOVE_BLUE);
    tft.fillRoundRect(firstFourButtonX + (fourButtonWidth + fourButtonGap) * 2, MODE_BUTTONS_Y, fourButtonWidth, MODE_BUTTONS_HEIGHT, 5, TFT_STOVE_GRAY);
    tft.fillRoundRect(firstFourButtonX + (fourButtonWidth + fourButtonGap) * 3, MODE_BUTTONS_Y, fourButtonWidth, MODE_BUTTONS_HEIGHT, 5, TFT_STOVE_GRAY);
    
    // 绘制模式文字
    tft.setTextColor(TFT_WHITE);  // 白色文字
    tft.setTextSize(1);           // 调小字体尺寸
    tft.setCursor(firstFourButtonX + 12, MODE_BUTTONS_Y + 10);
    tft.print("ECO");
    tft.setCursor(firstFourButtonX + fourButtonWidth + fourButtonGap + 12, MODE_BUTTONS_Y + 10);
    tft.print("SLP");  // SLEEP缩写为SLP节省空间
    tft.setCursor(firstFourButtonX + (fourButtonWidth + fourButtonGap) * 2 + 12, MODE_BUTTONS_Y + 10);
    tft.print("HEAT");
    tft.setCursor(firstFourButtonX + (fourButtonWidth + fourButtonGap) * 3 + 12, MODE_BUTTONS_Y + 10);
    tft.print("AUTO");
    updateWifiStatus(0);
}


void IPS240::initDisplay() {
    tft.init();
    tft.setRotation(0);
    drawAllIcons();

    // 初始化显示数据
    updateWeatherTemperature(0);
    updateTemperature(0);
    updateHumidity(0);
    updateSTOVEStatus(false);
    updateSTOVEtemperature(60, 22);
    updateSTOVEMode(4);
    tft.drawFastHLine(20, 130, 200, TFT_BLUE);
    tft.drawFastHLine(20, 131, 200, TFT_BLUE);
    setBrightness(normalBrightness);
    resetInactivityTimer(); // 初始化后重置计时器，防止屏幕立即熄灭
    LOG_INFO("初始化完成，正常亮度：%d%%", normalBrightness);
}



void IPS240::resetInactivityTimer() {
    lastOperationTime = millis();

    // 唤醒屏幕逻辑
    if (!isScreenOn) {
        setBrightness(preBrightness);
        isScreenOn = true;
        isDimmed = false;
        LOG_INFO("屏幕唤醒，亮度恢复至%d%%", brightness);
    } else if (isDimmed) {
        // 从低亮恢复正常亮度，使用normalBrightness而非当前亮度
        setBrightness(normalBrightness);
        isDimmed = false;
        LOG_INFO("屏幕唤醒，亮度从低亮恢复至%d%%", normalBrightness);
    }
}

void IPS240::Screen_Loop() {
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

void IPS240::checkAutoDimAndOff() {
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

void IPS240::updateDate(const String &dateStr) {
    currentDate = dateStr; // 保存当前日期
    tft.fillRect(DATE_X, DATE_Y, 60, 20, TFT_BACKGROUND);
    tft.setTextColor(TFT_DARK_TEXT);
    tft.setTextSize(2);
    tft.setCursor(DATE_X, DATE_Y);
    tft.print(dateStr);
}

void IPS240::updateTime(const String &timeStr) {
    currentTime = timeStr; // 保存当前时间
    tft.fillRect(TIME_X, TIME_Y, 100, 20, TFT_BACKGROUND);
    tft.setTextColor(TFT_DARK_TEXT);
    tft.setTextSize(2);
    tft.setCursor(TIME_X, TIME_Y);
    tft.print(timeStr);
}

void IPS240::updateTemperature(float temp) {
    currentTemperature = temp; // 保存当前本地温度
    tft.fillRect(TEMP_AREA_X + 40, TEMP_AREA_Y + 25, 50, 25, TFT_STOVE_BLUE);
    tft.setTextColor(TFT_STOVE_TEXT);
    tft.setTextSize(2);
    tft.setCursor(TEMP_AREA_X + 40, TEMP_AREA_Y + 25);
    tft.print(temp, 0);
    tft.print("C");
}

void IPS240::updateHumidity(float humid) { // 函数名同步改为湿度更新（原：updateHumidity）
    currentHumidity = humid; // 保存当前湿度
    tft.fillRect(HUMIDITY_AREA_X + 20, HUMIDITY_AREA_Y + 5, 50, 20, TFT_BACKGROUND);
    tft.setTextColor(TFT_DARK_TEXT);
    tft.setTextSize(2);
    tft.setCursor(HUMIDITY_AREA_X + 20, HUMIDITY_AREA_Y + 10);
    tft.print(humid, 0);
    tft.print("%");
}

void IPS240::updateWeatherTemperature(float temp) {
    currentWeatherTemperature = temp; // 保存当前网络天气温度
    tft.fillRect(WEATHER_AREA_X + 40, WEATHER_AREA_Y + 25, 50, 25, TFT_STOVE_BLUE);
    tft.setTextColor(TFT_STOVE_TEXT);
    tft.setTextSize(2);
    tft.setCursor(WEATHER_AREA_X + 40, WEATHER_AREA_Y + 25);
    tft.print(temp, 0);
    tft.print("C");
}

void IPS240::updateWeatherCondition(String &condition) {
    currentWeatherCondition = condition; // 保存当前天气状况
    tft.fillRect(CONDITION_AREA_X + 30, CONDITION_AREA_Y + 5, 60, 20, TFT_BACKGROUND);
    tft.setTextColor(TFT_DARK_TEXT);
    tft.setTextSize(2);
    tft.setCursor(CONDITION_AREA_X + 30, CONDITION_AREA_Y + 10);
    tft.print(condition);
}

void IPS240::updateSTOVEStatus(bool on) {
    currentSTOVEStatus = on; // 保存当前炉子开关状态
    tft.fillRect(STOVE_SWITCH_AREA_X + 160, STOVE_SWITCH_AREA_Y, 40, 15, TFT_BACKGROUND);
    tft.setTextColor(TFT_DARK_TEXT);
    tft.setTextSize(2);
    tft.setCursor(STOVE_SWITCH_AREA_X + 160, STOVE_SWITCH_AREA_Y);
    tft.print(on ? "ON" : "OFF");
    this->resetInactivityTimer();
}

void IPS240::updateSTOVEtemperature(int actualTemp, int presetTemp) {
    currentSTOVEtemperature = actualTemp; // 保存当前炉子实际温度
    
    // 清除原温度条和文字区域背景（只清除温度显示区域，不影响模式按钮）
    tft.fillRect(TEMP_BAR_X, TEMP_BAR_Y, TEMP_BAR_WIDTH + 80, 25, TFT_BACKGROUND);
    
    // 绘制温度（ACT在前，SET在后）
    tft.setTextColor(TFT_STOVE_GREEN);
    tft.setTextSize(2);
    tft.setCursor(TEMP_BAR_X + 5, TEMP_BAR_Y + 5);
    tft.print("ACT:");
    tft.print(actualTemp);
    tft.print("C");
    
    // 预设温度在同一行，中间留空
    tft.setTextColor(TFT_STOVE_BLUE);
    tft.setTextSize(2);
    tft.print("  SET:");
    tft.print(presetTemp);
    tft.print("C");
    
    this->resetInactivityTimer();
}

void IPS240::updateWifiStatus(int status, int size) {
    // 保存当前WiFi状态
    currentWifiStatus = status;
    
    // 如果当前显示全屏文本，则不更新WiFi图标
    if (isFullScreenText) {
        return;
    }
    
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

// 显示警告信息
void IPS240::showWarning(const String &warningText) {
    // 设置全屏文本状态
    isFullScreenText = true;
    
    // 清除屏幕，设置红色背景
    tft.fillScreen(TFT_RED);
    
    // 绘制醒目的红色感叹号
    int centerX = 120;
    int centerY = 80;
    int exclamationSize = 40;
    
    // 绘制感叹号的圆点
    tft.fillCircle(centerX, centerY, exclamationSize / 3, TFT_YELLOW);
    tft.drawCircle(centerX, centerY, exclamationSize / 3, TFT_WHITE);
    
    // 绘制感叹号的竖线
    tft.fillRect(centerX - 6, centerY + exclamationSize / 3 + 5, 12, exclamationSize, TFT_YELLOW);
    tft.drawRect(centerX - 6, centerY + exclamationSize / 3 + 5, 12, exclamationSize, TFT_WHITE);
    
    // 显示警告文字
    tft.setTextColor(TFT_WHITE, TFT_RED);
    tft.setTextSize(2);
    tft.setTextDatum(TC_DATUM); // 顶部居中对齐
    
    // 计算文本位置
    int textY = centerY + exclamationSize * 2;
    
    // 绘制警告标题
    tft.drawString("WARNING", centerX, textY);
    
    // 绘制警告内容
    tft.setTextSize(1.5);
    tft.drawString(warningText, centerX, textY + 30);
    
    // 记录当前状态
    lastOperationTime = millis();
    
    // 触发状态变化回调
    if (onStatusChanged) {
        onStatusChanged("warning_displayed");
    }
}

void IPS240::drawThermometerIcon(int x, int y) {
    const int width = 10;
    const int height = 24;
    const int bulbRadius = 6;
    const int mercuryWidth = 4;

    for (int r = bulbRadius; r > 0; r--) {
        uint16_t color = (r > bulbRadius - 2) ? TFT_RED : TFT_STOVE_TEXT;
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

void IPS240::drawCloudIcon(int x, int y) {
    const uint16_t CLOUD_COLOR = TFT_WHITE;
    const uint16_t BORDER_COLOR = TFT_BLACK;
    tft.fillCircle(x + 8, y + 8, 7, CLOUD_COLOR);
    tft.fillCircle(x + 18, y + 8, 7, CLOUD_COLOR);
    tft.fillCircle(x + 13, y + 12, 7, CLOUD_COLOR);
    tft.drawCircle(x + 8, y + 8, 7, BORDER_COLOR);
    tft.drawCircle(x + 18, y + 8, 7, BORDER_COLOR);
    tft.drawCircle(x + 13, y + 12, 7, BORDER_COLOR);
}

void IPS240::drawDropletIcon(int x, int y) {
    const int centerX = x + 6;
    const int centerY = y + 6;
    const int radius = 5;
    const int stemWidth = 3;
    const int stemHeight = 9;
    tft.fillCircle(centerX, centerY, radius, TFT_STOVE_BLUE);
    tft.drawCircle(centerX, centerY, radius, TFT_DARK_TEXT);
    tft.fillRect(centerX - stemWidth / 2, centerY, stemWidth, stemHeight, TFT_STOVE_BLUE);
    tft.fillCircle(centerX, centerY + stemHeight, stemWidth / 2, TFT_STOVE_BLUE);
}

void IPS240::drawBrightnessIcon(int x, int y) {
    tft.fillCircle(x + 5, y + 5, 5, TFT_STOVE_BLUE);
    for (int i = 0; i < 4; i++) {
        tft.drawLine(x + 5, y + 5,
                     x + 5 + 8 * cos(i * PI / 2),
                     y + 5 + 8 * sin(i * PI / 2),
                     TFT_DARK_TEXT);
    }
}

void IPS240::setBrightness(uint8_t value) {
    brightness = constrain(value, 0, 100);
    if (brightness == 0) {
        isScreenOn = false;
        isDimmed = false;
    } else {
        isScreenOn = true;
        // 移除亮度<50自动设置低亮模式的逻辑，避免影响正常亮度调节
        if (brightness > normalBrightness) {
            normalBrightness = brightness;
            calculateDimmedBrightness(); // 重新计算低亮值
        }
    }
    //
    uint16_t pwmValue = (brightness * 256) / 100;
    analogWrite(backSTOVEPin, pwmValue);
    LOG_DEBUG("屏幕亮度已设置为: %d%%", brightness);
    if (onStatusChanged) {
        LOG_INFO("回调函数被调用");
        onStatusChanged(getScreenInfoJson());
    }
    // 移除对resetInactivityTimer的调用，避免循环调用导致的状态混乱
}

int IPS240::getNormalBrightness() {
    return normalBrightness;
}

bool IPS240::isScreenActive() {
    return isScreenOn;
}

// 在 IPS240.cpp 中添加以下代码（对应头文件需声明）
unsigned long IPS240::getDimTime() {
    return this->dimTime; // 返回低亮延迟时间（毫秒）
}

unsigned long IPS240::getOffTime() {
    return this->offTime; // 返回熄灭延迟时间（毫秒）
}

String IPS240::getScreenInfoJson() {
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

// 更新炉子模式显示（支持4个模式）
void IPS240::updateSTOVEMode(int mode) {
    currentSTOVEMode = mode;
    
    // 4个模式按钮的布局参数（与drawAllIcons保持一致）
    const int fourButtonWidth = 50;
    const int fourButtonGap = 10;
    const int totalFourButtonsWidth = fourButtonWidth * 4 + fourButtonGap * 3;
    const int firstFourButtonX = (240 - totalFourButtonsWidth) / 2;
    
    // 清除所有模式按钮背景（使用更醒目的颜色）
    tft.fillRoundRect(firstFourButtonX, MODE_BUTTONS_Y, fourButtonWidth, MODE_BUTTONS_HEIGHT, 5, TFT_STOVE_GRAY);
    tft.fillRoundRect(firstFourButtonX + fourButtonWidth + fourButtonGap, MODE_BUTTONS_Y, fourButtonWidth, MODE_BUTTONS_HEIGHT, 5, TFT_STOVE_GRAY);
    tft.fillRoundRect(firstFourButtonX + (fourButtonWidth + fourButtonGap) * 2, MODE_BUTTONS_Y, fourButtonWidth, MODE_BUTTONS_HEIGHT, 5, TFT_STOVE_GRAY);
    tft.fillRoundRect(firstFourButtonX + (fourButtonWidth + fourButtonGap) * 3, MODE_BUTTONS_Y, fourButtonWidth, MODE_BUTTONS_HEIGHT, 5, TFT_STOVE_GRAY);

    // 根据模式设置高亮按钮（使用更鲜艳的颜色）
    if (mode == 1) {
        // ECO模式：节能模式（绿色高亮）
        tft.fillRoundRect(firstFourButtonX, MODE_BUTTONS_Y, fourButtonWidth, MODE_BUTTONS_HEIGHT, 5, TFT_STOVE_GREEN);
    } else if (mode == 2) {
        // SLEEP模式：睡眠模式（蓝色高亮）
        tft.fillRoundRect(firstFourButtonX + fourButtonWidth + fourButtonGap, MODE_BUTTONS_Y, fourButtonWidth, MODE_BUTTONS_HEIGHT, 5, TFT_STOVE_BLUE);
    } else if (mode == 3) {
        // HEAT模式：制热模式（红色高亮）
        tft.fillRoundRect(firstFourButtonX + (fourButtonWidth + fourButtonGap) * 2, MODE_BUTTONS_Y, fourButtonWidth, MODE_BUTTONS_HEIGHT, 5, TFT_RED);
    } else if (mode == 4) {
        // AUTO模式：自动模式（黄色高亮）
        tft.fillRoundRect(firstFourButtonX + (fourButtonWidth + fourButtonGap) * 3, MODE_BUTTONS_Y, fourButtonWidth, MODE_BUTTONS_HEIGHT, 5, TFT_YELLOW);
    }
    
    // 重新绘制模式文字（使用白色文字确保可读性）
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(1);
    tft.setCursor(firstFourButtonX + 12, MODE_BUTTONS_Y + 10);
    tft.print("ECO");
    tft.setCursor(firstFourButtonX + fourButtonWidth + fourButtonGap + 12, MODE_BUTTONS_Y + 10);
    tft.print("SLP");
    tft.setCursor(firstFourButtonX + (fourButtonWidth + fourButtonGap) * 2 + 12, MODE_BUTTONS_Y + 10);
    tft.print("HEAT");
    tft.setCursor(firstFourButtonX + (fourButtonWidth + fourButtonGap) * 3 + 12, MODE_BUTTONS_Y + 10);
    tft.print("AUTO");
    
    this->resetInactivityTimer();
}