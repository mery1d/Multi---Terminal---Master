// DHT11Sensor.cpp - DHT11 温湿度传感器类实现
#define LOG_MODULE_NAME   "DHT11"
#define LOG_MODULE_ENABLE LOG_MODULE_DHT11

#include "../../include/Hardware/DHT11Sensor.h"
#include "../../include/Log/LogUtil.h"
#include <Math.h>

// 构造函数：初始化引脚、计数器、数据有效性标志
DHT11Sensor::DHT11Sensor(uint8_t pin)
    : DHT_PIN(pin), dht(pin, DHT11),
      readCounter(0), lastReadTime(0),
      currentTemperature(-1), currentHumidity(-1),
      /********** 初始化：默认数据异常 **********/
      isDataValid(false) {
}

// 初始化传感器
void DHT11Sensor::begin() {
    dht.begin();
    readCounter = 0; // 重置计数器
    lastReadTime = 0; // 重置时间戳
    isDataValid = false; // 初始化后未读取数据，仍为异常
    LOG_INFO("DHT11传感器初始化完成，引脚: %d", DHT_PIN);
}

// 主循环函数：每2秒读取一次数据（非阻塞）
void DHT11Sensor::loop() {
    unsigned long currentMillis = millis();
    // 检查是否达到读取间隔
    if (currentMillis - lastReadTime >= READ_INTERVAL) {
        lastReadTime = currentMillis; // 更新时间戳
        readData(); // 读取并更新数据（含有效性判断）
    }
}

// 内部读取函数：更新温湿度属性 + 新增数据有效性判断
void DHT11Sensor::readData() {
    // 读取原始数据
    float newTemp = dht.readTemperature();
    float newHumi = dht.readHumidity();
    readCounter++;
    /********** 新增：默认本次读取异常，后续通过判断修正 **********/
    bool tempValid = false;
    bool humiValid = false;

    // 1. 先判断DHT库返回数据是否合法（排除NaN等无效值）
    if (!isnan(newTemp) && !isnan(newHumi)) {
        // 2. 再判断数据是否在DHT11标准有效范围内
        tempValid = (newTemp >= TEMP_MIN && newTemp <= TEMP_MAX);
        humiValid = (newHumi >= HUMI_MIN && newHumi <= HUMI_MAX);

        // 3. 仅当温湿度均有效时，才更新内部缓存
        if (tempValid && humiValid) {
            currentTemperature = round(newTemp);
            currentHumidity = round(newHumi);
            isDataValid = true; // 双数据有效 → 整体有效
            if (readCounter % 5 == 0) {
                LOG_DEBUG("DHT11数据更新（正常）- 温度: %.1f℃, 湿度: %.1f%%",
                          currentTemperature, currentHumidity);
            }
        } else {
            // 温湿度任一超限 → 数据异常，不更新缓存
            isDataValid = false;
            LOG_WARN("DHT11数据异常（超限）- 温度: %.1f℃（%s）, 湿度: %.1f%%（%s）",
                     newTemp, tempValid ? "正常" : "超限",
                     newHumi, humiValid ? "正常" : "超限");
        }
    } else {
        // DHT库返回无效值（如读取超时、传感器未响应）
        isDataValid = false;
        LOG_ERROR("DHT11读取失败（库返回无效值），保留上次有效数据");
    }
}

// 获取当前温度（返回内部属性值）
float DHT11Sensor::getTemperature() {
    return currentTemperature;
}

// 获取当前湿度（返回内部属性值）
float DHT11Sensor::getHumidity() {
    return currentHumidity;
}

// 打印当前温湿度数据（新增数据有效性标注）
void DHT11Sensor::printToSerial() {
    if (isDataValid) {
        LOG_INFO("环境数据（正常）- 温度: %.1f℃, 湿度: %.1f%%",
                 currentTemperature, currentHumidity);
    } else {
        LOG_WARN("环境数据（异常）- %s | 温度: %.1f℃, 湿度: %.1f%%",
                 getInvalidReason().c_str(),
                 currentTemperature, currentHumidity);
    }
}

/********** 新增：对外提供数据有效性判断接口 **********/
bool DHT11Sensor::isValid() {
    return isDataValid;
}

/********** 新增：获取数据异常原因（增强调试可读性） **********/
String DHT11Sensor::getInvalidReason() {
    // 1. 未初始化/未读取过数据（初始值-1）
    if (currentTemperature == -1 && currentHumidity == -1) {
        return "传感器未读取到有效数据（可能未初始化或首次读取未完成）";
    }
    // 2. 温度超限
    if (currentTemperature < TEMP_MIN || currentTemperature > TEMP_MAX) {
        return String("温度超限（有效范围：") + TEMP_MIN + "~" + TEMP_MAX + "℃）";
    }
    // 3. 湿度超限
    if (currentHumidity < HUMI_MIN || currentHumidity > HUMI_MAX) {
        return String("湿度超限（有效范围：") + HUMI_MIN + "~" + HUMI_MAX + "%RH）";
    }
    // 4. 其他异常（如传感器读取失败但缓存了历史无效数据）
    return "未知异常（建议检查传感器连接或重新初始化）";
}
