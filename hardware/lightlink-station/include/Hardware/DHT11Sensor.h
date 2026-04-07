#ifndef DHT11_SENSOR_H
#define DHT11_SENSOR_H

#include <DHT.h>

class DHT11Sensor {
private:
    const uint8_t DHT_PIN; // 传感器连接引脚
    DHT dht; // DHT库实例
    uint8_t readCounter; // 读取计数器（用于控制日志频率）
    unsigned long lastReadTime; // 上次读取时间戳
    const unsigned long READ_INTERVAL = 5000; // 读取间隔（5秒）

    // 内部温湿度属性
    float currentTemperature; // 当前温度
    float currentHumidity; // 当前湿度
    /********** 新增：温湿度数据有效性标志 **********/
    bool isDataValid; // true=数据正常，false=数据异常（初始默认异常）
    /********** 新增：DHT11标准有效范围（可根据需求调整） **********/
    const float TEMP_MIN = 0.0f; // 温度最低有效值（℃）
    const float TEMP_MAX = 50.0f; // 温度最高有效值（℃）
    const float HUMI_MIN = 20.0f; // 湿度最低有效值（%RH）
    const float HUMI_MAX = 90.0f; // 湿度最高有效值（%RH）

public:
    DHT11Sensor(uint8_t pin); // 构造函数
    void begin(); // 初始化传感器
    void loop(); // 主循环函数，处理定时读取
    float getTemperature(); // 获取当前温度
    float getHumidity(); // 获取当前湿度
    void printToSerial(); // 打印温湿度数据
    /********** 新增：对外提供数据有效性判断接口 **********/
    bool isValid(); // 判断当前温湿度数据是否正常
    /********** 新增：获取数据异常原因（可选，增强调试） **********/
    String getInvalidReason(); // 返回数据异常的具体原因（如温度超限、传感器未初始化等）

private:
    // 实际读取数据的内部函数
    void readData();
};

#endif  // DHT11_SENSOR_H
