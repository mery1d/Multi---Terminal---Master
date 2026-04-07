// #include "../../include/Network/BlinkerHandler.h"
// #include "../../include/Log/LogUtil.h"
// #include "../../include/Config/ProjectConfig.h"
//
// // 必须在包含Blinker.h之前定义这些宏
// #define BLINKER_WIFI           // 启用WiFi连接
// #define BLINKER_MIOT_LIGHT     // 启用米家IoT灯光协议
// #include <Blinker.h>           // 点灯科技库
//
//
// BlinkerButton btn_t((char *) "S_T");
// BlinkerButton btn_c((char *) "S_C");
// BlinkerSlider slider1((char *) "slid1");
// BlinkerSlider slider2((char *) "slid2");
//
//
//
// IPS240 *IPS_Temp = nullptr;
//
// void handleBtn_t(const String &state) {
//     if (Light_Temp == nullptr || IPS_Temp == nullptr) {
//         LOG_ERROR("硬件指针未初始化");
//         return;
//     }
//
//
//     if (state == "on") {
//         Light_Temp->turnOn();
//         btn_t.print("on");
//         IPS_Temp->updateLightStatus(true);
//         IPS_Temp->updateLightBrightness(Light_Temp->getCurrentBrightnessPercent());
//         IPS_Temp->updateLightMode(Light_Temp->getCurrentMode());
//         LOG_INFO("APP控制：开启Light");
//     } else {
//         Light_Temp->turnOff();
//         btn_t.print("off");
//         IPS_Temp->updateLightStatus(false);
//         IPS_Temp->updateLightBrightness(0);
//         IPS_Temp->updateLightMode(4);
//         LOG_INFO("APP控制：关闭Light");
//     }
// }
//
// void handleBtn_c(const String &state) {
//     if (Light_Temp == nullptr || IPS_Temp == nullptr) {
//         LOG_ERROR("硬件指针未初始化");
//         return;
//     }
//
//     if (state == "on" && Light_Temp->isLightOn()) {
//         LightColorMode currentMode = Light_Temp->getCurrentMode();
//         LightColorMode newMode = static_cast<LightColorMode>((currentMode + 1) % 4);
//         Light_Temp->setColorMode(newMode);
//
//         const char *modeStr = (newMode == MODE_Light1) ? "仅Light1亮" : (newMode == MODE_Light2) ? "仅Light2亮" : "双灯同时亮";
//         LOG_INFO("APP控制：模式切换为「%s」", modeStr);
//
//         IPS_Temp->updateLightMode(newMode);
//         uint8_t miotMode = (newMode == MODE_Light1)
//                                ? BLINKER_CMD_MIOT_READING
//                                : (newMode == MODE_Light2)
//                                      ? BLINKER_CMD_MIOT_NIGHT
//                                      : BLINKER_CMD_MIOT_DAY;
//         BlinkerMIOT.mode(miotMode);
//         BlinkerMIOT.print();
//     }
//     btn_c.print(state);
// }
//
// void slider1_callback(int32_t value) {
//     if (Light_Temp == nullptr || IPS_Temp == nullptr) {
//         LOG_ERROR("硬件指针未初始化");
//         return;
//     }
//
//     int brightness = constrain(value, 0, 100);
//     if (Light_Temp->isLightOn()) {
//         Light_Temp->setBrightnessPercent(brightness);
//         slider1.print(brightness);
//         IPS_Temp->updateLightBrightness(brightness);
//         LOG_DEBUG("APP滑块：灯亮度调节至%d%%", brightness);
//     }
// }
//
// void slider2_callback(int32_t value) {
//     if (IPS_Temp == nullptr) {
//         LOG_ERROR("屏幕指针未初始化");
//         return;
//     }
//
//     const int32_t MIN_BRIGHTNESS = 0;
//     const int32_t MAX_BRIGHTNESS = 100;
//     int32_t clampedValue = constrain(value, MIN_BRIGHTNESS, MAX_BRIGHTNESS);
//     // 重置屏幕活动定时器
//     IPS_Temp->resetInactivityTimer();
//     IPS_Temp->setBrightness(clampedValue);
//     if (clampedValue == 0) {
//         LOG_INFO("手动关闭屏幕");
//     } else {
//         LOG_INFO("APP滑块：屏幕亮度已调节至(%d%%)", clampedValue);
//     }
//     slider2.print(clampedValue);
// }
//
// void miotPowerState(const String &state) {
//     if (Light_Temp == nullptr || IPS_Temp == nullptr) {
//         LOG_ERROR("硬件指针未初始化");
//         return;
//     }
//
//     if (state == BLINKER_CMD_ON) {
//         Light_Temp->turnOn();
//         IPS_Temp->updateLightStatus(true);
//         IPS_Temp->updateLightBrightness(Light_Temp->getCurrentBrightnessPercent());
//         IPS_Temp->updateLightMode(Light_Temp->getCurrentMode());
//         btn_t.print("on");
//         LOG_INFO("小爱同学：开启Light");
//     } else if (state == BLINKER_CMD_OFF) {
//         Light_Temp->turnOff();
//         IPS_Temp->updateLightStatus(false);
//         IPS_Temp->updateLightBrightness(0);
//         IPS_Temp->updateLightMode(4);
//         btn_t.print("off");
//         LOG_INFO("小爱同学：关闭Light");
//     }
//     BlinkerMIOT.powerState(Light_Temp->isLightOn() ? "on" : "off");
//     BlinkerMIOT.print();
// }
//
// void miotBright(const String &bright) {
//     if (Light_Temp == nullptr || IPS_Temp == nullptr) {
//         LOG_ERROR("硬件指针未初始化");
//         return;
//     }
//
//     int LightBright = constrain(bright.toInt(), 0, 100);
//     if (Light_Temp->isLightOn()) {
//         Light_Temp->setBrightnessPercent(LightBright);
//         IPS_Temp->updateLightBrightness(LightBright);
//         BlinkerMIOT.brightness(LightBright);
//         BlinkerMIOT.print();
//         slider1.print(LightBright);
//         LOG_INFO("小爱同学：灯亮度调节至%d%%", LightBright);
//     }
// }
//
// void miotMode(uint8_t mode) {
//     if (Light_Temp == nullptr || IPS_Temp == nullptr) {
//         LOG_ERROR("硬件指针未初始化");
//         return;
//     }
//
//     if (!(Light_Temp->isLightOn())) {
//         return;
//     }
//
//     LightColorMode newMode = MODE_BOTH; // 默认模式
//
//     if (mode == BLINKER_CMD_MIOT_DAY) {
//         newMode = MODE_BOTH;
//         LOG_INFO("小爱同学：切换至白天模式");
//     } else if (mode == BLINKER_CMD_MIOT_NIGHT) {
//         newMode = MODE_Light2;
//         LOG_INFO("小爱同学：切换至夜间模式");
//     } else if (mode == BLINKER_CMD_MIOT_READING) {
//         newMode = MODE_Light1;
//         LOG_INFO("小爱同学：切换至阅读模式");
//     } else {
//         LOG_WARN("收到未知模式指令: %d", mode);
//         return;
//     }
//
//     Light_Temp->setColorMode(newMode);
//     BlinkerMIOT.mode(mode);
//     BlinkerMIOT.print();
//     IPS_Temp->updateLightMode(newMode);
//     btn_c.print("on");
// }
//
// void Btn_t(const String &state) {
//     if (state == "on") {
//         btn_t.print("on");
//         LOG_INFO("按键控制: 打开Light");
//     } else {
//         btn_t.print("off");
//         LOG_INFO("按键控制: 关闭Light");
//     }
// }
//
// void Btn_c(const String &state) {
// }
//
// void Slider1(int32_t value) {
//     int brightness = constrain(value, 0, 100);
//     slider1.print(brightness);
//     LOG_DEBUG("按键控制：灯亮度调节至%d%%", brightness);
// }
//
// void Slider2(int32_t value) {
//     int brightness = constrain(value, 0, 100);
//     slider1.print(brightness);
//     LOG_DEBUG("按键控制：屏幕亮度调节至%d%%", brightness);
// }
//
// void BlinkerHandler_Init(LightController *Light, IPS240Display *IPS) {
//     // 检查输入指针有效性
//     if (Light == nullptr || IPS == nullptr) {
//         LOG_ERROR("初始化失败：硬件指针为空");
//         return;
//     }
//
//     // 保存硬件指针
//     Light_Temp = Light;
//     IPS_Temp = IPS;
//
//     // 初始化Blinker
//     Blinker.begin(BLINKER_DEVICE_KEY, WIFI_SSID_1, WIFI_PASSWORD_1);
//     LOG_INFO("Blinker初始化完成");
//
//     // 绑定回调函数
//     btn_t.attach(handleBtn_t);
//     btn_c.attach(handleBtn_c);
//     slider1.attach(slider1_callback);
//     slider2.attach(slider2_callback);
//
//     BlinkerMIOT.attachPowerState(miotPowerState);
//     BlinkerMIOT.attachBrightness(miotBright);
//     BlinkerMIOT.attachMode(miotMode);
//
//     LOG_INFO("Blinker回调函数注册完成");
// }
//
// void BlinkerHandler_Loop() {
//     Blinker.run();
// }
//
//
