// 模块日志配置
#define LOG_MODULE_NAME "MAIN"
#include <Arduino.h>
#include "Hardware/Input/ButtonManager.h"
#include "Hardware/Core/WindmillLight.h"
#include "Hardware/Communication/APControl.h"
#include "Hardware/Communication/BLEControl.h"
#include "Hardware/Input/RotaryEncoder.h"
#include "Hardware/Input/RotaryEncoderManager.h"
#include "Log/LogUtil.h"
#include "UserHandlers.h"

// 创建按键管理器对象
ButtonManager buttonManager;
// 创建风车灯对象，使用正确的引脚配置
// 风车电机：IN1=0, IN2=9；灯：IN3=2, IN4=10
WindmillLight windmillLight(0, 9, 2, 10);

// 创建AP控制对象
APControl apControl(windmillLight);

// 创建BLE控制对象
BLEControl bleControl(windmillLight);

// 使用旋转编码器管理器，支持多个旋转编码器，在创建时初始化
// 编码器1: A=1, B=3
// 编码器2: A=4, B=5
RotaryEncoderManager encoderManager;

// 定义LED引脚为GPIO8
#define LED_PIN 8

// LED闪烁相关变量
bool isBlinking = false;
int blinkCount = 0;
unsigned long lastBlinkTime = 0;
bool blinkState = false;

void encoderCallback(RotaryDirection direction, float angle) {
    // 注意：这个回调函数无法区分是哪个编码器触发的
    // 如果需要区分不同编码器的事件，请为每个编码器设置单独的回调函数
    switch (direction) {
        case ROTARY_CW:
            LOG_INFO("旋转编码器: 顺时针, 角度: %.1f°", angle);
            break;
        case ROTARY_CCW:
            LOG_INFO("旋转编码器: 逆时针, 角度: %.1f°", angle);
            break;
        case ROTARY_NONE:
            break;
    }
}

// 为编码器1设置的回调函数 - 控制灯亮度
void encoder1Callback(RotaryDirection direction, float angle) {
    static int brightness = windmillLight.getLightBrightness();
    
    // 同步静态变量与实际状态（处理蓝牙或其他方式调整后的状态变化）
    brightness = windmillLight.getLightBrightness();
    
    switch (direction) {
        case ROTARY_CW:
            // 顺时针：开并且增加亮度
            if (brightness < 100) {
                brightness++;
                // 如果灯是关闭状态，打开灯
                if (!windmillLight.isLightOn()) {
                    windmillLight.turnLightOn();
                    // 同步亮度值，因为turnLightOn可能会自动设置为1
                    brightness = windmillLight.getLightBrightness();
                } else {
                    windmillLight.setLightBrightness(brightness);
                }
                LOG_INFO("旋转编码器1控制灯: 顺时针, 亮度: %d, 角度: %.1f°", 
                         brightness, angle);
            }
            break;
        case ROTARY_CCW:
            // 逆时针：减少亮度，直到关闭
            if (brightness > 0) {
                brightness--;
                windmillLight.setLightBrightness(brightness);
                LOG_INFO("旋转编码器1控制灯: 逆时针, 亮度: %d, 角度: %.1f°", 
                         brightness, angle);
            } else if (brightness == 0 && windmillLight.isLightOn()) {
                // 亮度为0且灯是打开状态，关闭灯
                windmillLight.turnLightOff();
                LOG_INFO("旋转编码器1控制灯: 逆时针, 亮度: 0, 关闭灯, 角度: %.1f°", 
                         angle);
            }
            break;
        case ROTARY_NONE:
            return;
    }
    
    // 更新状态到Web界面
    apControl.updateState();
    // 更新状态到蓝牙
    bleControl.sendStatusUpdate();
}

// 为编码器2设置的回调函数 - 控制电机转速
void encoder2Callback(RotaryDirection direction, float angle) {
    static int speed = windmillLight.getWindmillSpeed();
    
    // 同步静态变量与实际状态（处理蓝牙或其他方式调整后的状态变化）
    speed = windmillLight.getWindmillSpeed();
    
    switch (direction) {
        case ROTARY_CW:
            // 顺时针：开并且增加转速
            if (speed < 100) {
                speed++;
                // 如果风车是关闭状态，打开风车
                if (!windmillLight.isWindmillOn()) {
                    windmillLight.turnWindmillOn();
                    // 同步转速值，因为turnWindmillOn可能会自动设置为1
                    speed = windmillLight.getWindmillSpeed();
                } else {
                    windmillLight.setWindmillSpeed(speed);
                }
                LOG_INFO("旋转编码器2控制电机: 顺时针, 转速: %d, 角度: %.1f°", 
                         speed, angle);
            }
            break;
        case ROTARY_CCW:
            // 逆时针：减少转速，直到关闭
            if (speed > 0) {
                speed--;
                windmillLight.setWindmillSpeed(speed);
                LOG_INFO("旋转编码器2控制电机: 逆时针, 转速: %d, 角度: %.1f°", 
                         speed, angle);
            } else if (speed == 0 && windmillLight.isWindmillOn()) {
                // 转速为0且风车是打开状态，关闭风车
                windmillLight.turnWindmillOff();
                LOG_INFO("旋转编码器2控制电机: 逆时针, 转速: 0, 关闭风车, 角度: %.1f°", 
                         angle);
            }
            break;
        case ROTARY_NONE:
            return;
    }
    
    // 更新状态到Web界面
    apControl.updateState();
    // 更新状态到蓝牙
    bleControl.sendStatusUpdate();
}

void setup() {
  // 1. 先初始化串口（LogBackend）
  LogBackend::init();
  
  // 2. 初始化旋转编码器管理器（关键步骤：放在最前面）
  encoderManager.init(std::vector<int>{4, 5, 1, 3});
  
  // 3. 延迟1秒，让编码器稳定后再初始化其他设备
  LOG_INFO("编码器初始化完成，等待1秒后初始化其他设备...");
  delay(1000);
  
  // 4. 初始化按键
  buttonManager.init(std::vector<int>{6, 7});
  
  // 5. 其他初始化...
  // 初始化LED_PIN引脚为输出模式
  pinMode(LED_PIN, OUTPUT);
  // 初始状态LED熄灭（ESP32C3是低电平驱动，所以HIGH表示熄灭）
  digitalWrite(LED_PIN, HIGH);
  
  // 6. 初始化风车灯
  windmillLight.init();
  
  // 7. 初始化BLE控制
  bleControl.setAPControl(&apControl);
  bleControl.init();

  // 8. 设置按键回调函数
  buttonManager.setCallback(0, handleButtonEvent1);
  buttonManager.setCallback(1, handleButtonEvent2);

  // 9. 为每个编码器设置单独的回调函数
  encoderManager.setCallback(0, encoder1Callback);  // 为编码器1设置回调
  encoderManager.setCallback(1, encoder2Callback);  // 为编码器2设置回调
  
  // 10. 注册双按键长按事件回调，用于手动控制AP模式
  buttonManager.setBothButtonsCallback([](BothButtonEvent event) {
    if (event == BOTH_BUTTONS_LONG_PRESS) {
      // 启动LED闪烁三次
      isBlinking = true;
      blinkCount = 0;
      lastBlinkTime = millis();
      blinkState = false;
      
      if (!apControl.isRunning()) {
        apControl.start("WindmillLight", "12345678", 0); // 启动AP模式，0表示不自动关闭
        LOG_INFO("双按键长按触发AP模式");
      } else {
        apControl.stop();
        LOG_INFO("双按键长按关闭AP模式");
      }
    }
  });
  
  delay(500);
  
  LOG_INFO("系统初始化完成，包括按键和风车灯功能");
  LOG_INFO("编码器1引脚: A=1, B=3");
  LOG_INFO("编码器2引脚: A=4, B=5");
  LOG_INFO("双按键长按可启动AP模式，WiFi名称: WindmillLight, 密码: 12345678");
  LOG_INFO("蓝牙功能已启动，请搜索蓝牙设备: WindmillLight");
  LOG_INFO("已实施软件优化方案：编码器优先初始化、增加去抖时间、优化扫描优先级");
}

void loop() {
  // 最高优先级：扫描所有旋转编码器
  encoderManager.scan();
  
  // 短暂延迟，避免扫描过快
  delayMicroseconds(100);
  
  // 其次：使用按键管理器扫描所有按键
  buttonManager.scan();
  
  // 再次：处理Web服务器和WebSocket请求
  apControl.handleClient();
  
  // 最后：检查运行时间是否超时
  if (windmillLight.checkRunTimeTimeout()) {
    // 设备已超时关闭，更新状态到Web界面和蓝牙
    apControl.updateState();
    apControl.sendStateToAllClients();
    bleControl.sendStatusUpdate();
    LOG_INFO("设备已超时关闭，状态已同步到Web界面和蓝牙");
  }
  
  // 处理LED非阻塞闪烁
  if (isBlinking) {
    if (millis() - lastBlinkTime >= 500) { // 500ms闪烁一次
      lastBlinkTime = millis();
      blinkState = !blinkState;
      digitalWrite(LED_PIN, blinkState ? LOW : HIGH); // LOW表示亮，HIGH表示灭
      
      if (blinkState) { // 每次亮灯计数一次
        blinkCount++;
        if (blinkCount >= 3) { // 闪烁3次后停止
          isBlinking = false;
          // 检查AP模式是否正在运行，决定LED最终状态
          if (apControl.isRunning()) {
            digitalWrite(LED_PIN, LOW); // AP模式运行中，保持常亮
          } else {
            digitalWrite(LED_PIN, HIGH); // AP模式未运行，恢复熄灭状态
          }
        }
      }
    }
  }
  
  // 最小延迟，确保实时性
  delay(1);
}
