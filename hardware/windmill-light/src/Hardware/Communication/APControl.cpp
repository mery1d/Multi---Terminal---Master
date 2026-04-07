// 模块日志配置
#define LOG_MODULE_NAME "AP_CONTROL"
#include <Arduino.h>
#include "Hardware/Communication/APControl.h"
#include "Hardware/Communication/BLEControl.h"
#include "Hardware/Core/WindmillLight.h"
#include "Log/LogUtil.h"

// 外部BLE控制对象声明
extern BLEControl bleControl;

// 定义端口号
#define WEB_SERVER_PORT 80
#define DNS_SERVER_PORT 53

// 定义AP默认配置
#define DEFAULT_AP_SSID "WindmillLight"
#define DEFAULT_AP_PASSWORD "12345678"
#define DEFAULT_TIMEOUT_MINUTES 0 // 0表示不自动关闭
#define DEFAULT_CHANNEL 1 // WiFi信道
#define DEFAULT_MAX_CONN 4 // 最大连接数

/**
 * 构造函数
 */
APControl::APControl(WindmillLight& windmillLight) : 
    windmillLight_(windmillLight),
    server_(WEB_SERVER_PORT),
    webSocket_(81), // WebSocket使用端口81
    startTime_(0),
    timeoutMinutes_(DEFAULT_TIMEOUT_MINUTES),
    isRunning_(false),
    lastStateUpdate_(0),
    isAllOn_(false),
    isWindmillOn_(false),
    isLightOn_(false),
    windmillClockwise_(true),
    windmillSpeed_(0),
    lightBrightness_(0),
    maxRunTime_(windmillLight.getMaxRunTime()) { // 从WindmillLight获取默认最大运行时间
}

/**
 * 析构函数
 */
APControl::~APControl() {
    stop();
}

/**
 * 启动AP模式
 */
void APControl::start(const char* ssid, const char* password, int timeoutMinutes) {
    if (isRunning_) {
        LOG_INFO("AP模式已经在运行");
        return;
    }
    
    // 配置超时时间
    timeoutMinutes_ = timeoutMinutes;
    
    // 输出详细的启动信息
    LOG_INFO("开始启动AP模式...");
    LOG_INFO("SSID: %s", ssid);
    LOG_INFO("Password: %s", password ? password : "无");
    LOG_INFO("Timeout: %d分钟", timeoutMinutes_);
    
    // 配置WiFi模式
    LOG_INFO("设置WiFi模式为AP...");
    WiFi.mode(WIFI_OFF);
    delay(200);
    WiFi.mode(WIFI_AP);
    delay(1000); // 增加延迟时间，确保WiFi模式切换完成
    
    // 配置AP参数
    LOG_INFO("配置AP参数...");
    bool apStarted = false;
    if (password && strlen(password) >= 8) {
        // 使用Arduino API启动AP，带密码
        apStarted = WiFi.softAP(ssid, password, DEFAULT_CHANNEL, false, DEFAULT_MAX_CONN);
    } else {
        // 使用Arduino API启动AP，无密码
        apStarted = WiFi.softAP(ssid, NULL, DEFAULT_CHANNEL, false, DEFAULT_MAX_CONN);
    }
    
    // 检查AP是否启动成功
    if (!apStarted) {
        LOG_ERROR("AP模式启动失败");
        return;
    }
    
    // 延迟一段时间，确保AP完全启动
    delay(2000);
    
    // 获取AP IP地址
    IPAddress ip = WiFi.softAPIP();
    LOG_INFO("AP IP地址: %d.%d.%d.%d", ip[0], ip[1], ip[2], ip[3]);
    
    // 获取MAC地址
    uint8_t macAddr[6];
    WiFi.softAPmacAddress(macAddr);
    LOG_INFO("AP MAC地址: %02X:%02X:%02X:%02X:%02X:%02X", 
             macAddr[0], macAddr[1], macAddr[2], macAddr[3], macAddr[4], macAddr[5]);
    
    // 检查AP状态
    LOG_INFO("AP状态: 已启动");
    LOG_INFO("当前连接数: %d", WiFi.softAPgetStationNum());
    
    // 初始化DNS服务器，将所有DNS请求重定向到AP的IP地址
    LOG_INFO("初始化DNS服务器...");
    dnsServer_.setErrorReplyCode(DNSReplyCode::NoError);
    bool dnsStarted = dnsServer_.start(DNS_SERVER_PORT, "*", ip);
    if (dnsStarted) {
        LOG_INFO("DNS服务器已启动，端口: %d", DNS_SERVER_PORT);
    } else {
        LOG_ERROR("DNS服务器启动失败");
        // 继续执行，DNS失败不影响基本AP功能
    }
    
    // 初始化Web服务器
    LOG_INFO("初始化Web服务器...");
    initWebServer();
    
    // 初始化WebSocket服务器
    LOG_INFO("初始化WebSocket服务器...");
    initWebSocket();
    
    // 记录启动时间
    startTime_ = millis();
    isRunning_ = true;
    lastStateUpdate_ = millis();
    
    // 更新初始状态
    updateState();
    
    // 不立即发送初始状态，等待有客户端连接后再发送
    // sendStateToAllClients();
    
    // AP模式启动，LED常亮（ESP32C3是低电平驱动，所以LOW表示亮）
    digitalWrite(8, LOW);
    
    if (timeoutMinutes_ > 0) {
        LOG_INFO("AP控制已启动，%d分钟后自动关闭", timeoutMinutes_);
    } else {
        LOG_INFO("AP控制已启动，无自动关闭超时");
    }
    
    // 更新状态到蓝牙
    bleControl.sendStatusUpdate();
}

/**
 * 停止AP模式
 */
void APControl::stop() {
    if (!isRunning_) {
        return;
    }
    
    // 停止Web服务器
    server_.stop();
    
    // WebSocket服务器会在析构时自动停止
    
    // 停止DNS服务器
    dnsServer_.stop();
    
    // 关闭AP模式
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_OFF);
    
    isRunning_ = false;
    
    // AP模式关闭，LED熄灭（ESP32C3是低电平驱动，所以HIGH表示灭）
    digitalWrite(8, HIGH);
    
    LOG_INFO("AP模式已停止");
    
    // 更新状态到蓝牙
    bleControl.sendStatusUpdate();

}

/**
 * 检查AP模式是否正在运行
 */
bool APControl::isRunning() const {
    return isRunning_;
}

/**
 * 处理Web服务器请求
 */
void APControl::handleClient() {
    if (!isRunning_) {
        return;
    }
    
    // 处理DNS请求
    dnsServer_.processNextRequest();
    
    // 处理Web服务器请求
    server_.handleClient();
    
    // 处理WebSocket请求
    webSocket_.loop();
    
    // 定期检查状态更新（每500ms）
    if (millis() - lastStateUpdate_ >= 500) {
        updateState();
        sendStateToAllClients();
        lastStateUpdate_ = millis();
    }
    
    // 检查超时
    checkTimeout();
}

/**
 * 更新设备状态
 */
void APControl::updateState() {
    if (!isRunning_) {
        return;
    }
    
    // 获取当前状态
    isWindmillOn_ = windmillLight_.isWindmillOn();
    isLightOn_ = windmillLight_.isLightOn();
    isAllOn_ = (isWindmillOn_ && isLightOn_);
    windmillClockwise_ = windmillLight_.getWindmillDirection();
    windmillSpeed_ = windmillLight_.getWindmillSpeed();
    lightBrightness_ = windmillLight_.getLightBrightness();
    
    // 从WindmillLight获取最新的最大运行时间
    maxRunTime_ = windmillLight_.getMaxRunTime();
    
    // 本地状态已更新，无需发送
}

/**
 * 初始化Web服务器
 */
void APControl::initWebServer() {
    // 路由设置
    server_.on("/", HTTP_GET, std::bind(&APControl::handleStatusPage, this));
    server_.on("/control", HTTP_POST, std::bind(&APControl::handleControl, this));
    server_.on("/state", HTTP_GET, std::bind(&APControl::handleState, this));
    server_.onNotFound(std::bind(&APControl::handleNotFound, this));
    
    // 启动服务器
    server_.begin();
    LOG_INFO("Web服务器已启动，端口: %d", WEB_SERVER_PORT);
}



/**
 * 检查是否超时
 */
void APControl::checkTimeout() {
    // 如果超时时间为0，则不检查超时，AP一直开着
    if (timeoutMinutes_ <= 0) {
        return;
    }
    
    if (millis() - startTime_ >= (unsigned long)timeoutMinutes_ * 60 * 1000) {
        // 检查是否有客户端连接
        if (WiFi.softAPgetStationNum() == 0) {
            LOG_INFO("AP模式超时，没有客户端连接，自动关闭");
            stop();
        } else {
            // 有客户端连接，重置超时时间
            startTime_ = millis();
            LOG_INFO("有客户端连接，重置AP超时时间");
        }
    }
}

/**
 * 处理根路径请求
 */
void APControl::handleRoot() {
    // 先更新状态
    updateState();
    
    // 创建带状态参数的URL
    String redirectUrl = "/?isWindmillOn=" + String(isWindmillOn_ ? "true" : "false") + 
                        "&isLightOn=" + String(isLightOn_ ? "true" : "false") + 
                        "&brightness=" + String(lightBrightness_) + 
                        "&speed=" + String(windmillSpeed_);
    
    // 重定向到带状态参数的URL
    server_.sendHeader("Location", redirectUrl);
    server_.send(302, "text/plain", "Redirecting...");
}

/**
 * 处理带状态参数的根路径请求
 */
void APControl::handleStatusPage() {
    String html = "<!DOCTYPE html>\n";
    html += "<html lang=\"zh-CN\">\n";
    html += "<head>\n";
    html += "    <meta charset=\"UTF-8\">\n";
    html += "    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n";
    // 移除自动刷新，使用WebSocket实时更新

    html += "    <title>风车灯控制</title>\n";
    html += "    <style>\n";
    html += "        * {\n";
    html += "            margin: 0;\n";
    html += "            padding: 0;\n";
    html += "            box-sizing: border-box;\n";
    html += "        }\n";
    html += "        body {\n";
        html += "            font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, Oxygen, Ubuntu, Cantarell, sans-serif;\n";
        html += "            background: #faf8f1;\n";
        html += "            min-height: 100vh;\n";
        html += "            display: flex;\n";
        html += "            justify-content: center;\n";
        html += "            align-items: center;\n";
        html += "            padding: 20px;\n";
        html += "        }\n";
    html += "        .app-container {\n";
    html += "            background: white;\n";
    html += "            border-radius: 20px;\n";
    html += "            box-shadow: 0 20px 60px rgba(0, 0, 0, 0.15);\n";
    html += "            padding: 30px;\n";
    html += "            width: 100%;\n";
    html += "            max-width: 400px;\n";
    html += "        }\n";
    html += "        h1 {\n";
    html += "            text-align: center;\n";
    html += "            color: #333;\n";
    html += "            margin-bottom: 25px;\n";
    html += "            font-weight: 600;\n";
    html += "        }\n";
    html += "        .status-card {\n";
    html += "            background: linear-gradient(135deg, #e6f3ff 0%, #b3d9ff 100%);\n";
    html += "            border-radius: 12px;\n";
    html += "            padding: 18px;\n";
    html += "            margin-bottom: 25px;\n";
    html += "            text-align: center;\n";
    html += "        }\n";
    html += "        #current-status {\n";
    html += "            font-size: 16px;\n";
    html += "            color: #555;\n";
    html += "            line-height: 1.5;\n";
    html += "        }\n";
    html += "        .toggle-container {\n";
    html += "            display: flex;\n";
    html += "            justify-content: center;\n";
    html += "            align-items: center;\n";
    html += "            margin-bottom: 30px;\n";
    html += "        }\n";
    html += "        .toggle-row {\n";
    html += "            display: flex;\n";
    html += "            justify-content: space-between;\n";
    html += "            margin-bottom: 30px;\n";
    html += "        }\n";
    html += "        .toggle-row .toggle-container {\n";
    html += "            flex: 1;\n";
    html += "            margin-bottom: 0;\n";
    html += "        }\n";
    html += "        .toggle-label {\n";
    html += "            font-size: 18px;\n";
    html += "            font-weight: 500;\n";
    html += "            color: #333;\n";
    html += "            margin-right: 15px;\n";
    html += "        }\n";
    html += "        .toggle-switch {\n";
    html += "            position: relative;\n";
    html += "            display: inline-block;\n";
    html += "            width: 90px;\n";
    html += "            height: 45px;\n";
    html += "        }\n";
    html += "        .toggle-switch input {\n";
    html += "            opacity: 0;\n";
    html += "            width: 0;\n";
    html += "            height: 0;\n";
    html += "        }\n";
    html += "        .slider {\n";
    html += "            position: absolute;\n";
    html += "            cursor: pointer;\n";
    html += "            top: 0;\n";
    html += "            left: 0;\n";
    html += "            right: 0;\n";
    html += "            bottom: 0;\n";
    html += "            background-color: #e2e8f0;\n";
    html += "            transition: .4s ease;\n";
    html += "            border-radius: 45px;\n";
    html += "        }\n";
    html += "        .slider:before {\n";
    html += "            position: absolute;\n";
    html += "            content: \"\";\n";
    html += "            height: 37px;\n";
    html += "            width: 37px;\n";
    html += "            left: 4px;\n";
    html += "            bottom: 4px;\n";
    html += "            background-color: white;\n";
    html += "            transition: .4s ease;\n";
    html += "            border-radius: 50%;\n";
    html += "            box-shadow: 0 2px 8px rgba(0, 0, 0, 0.15);\n";
    html += "        }\n";
    html += "        input:checked + .slider {\n";
    html += "            background-color: #00bfff;\n";
    html += "        }\n";
    html += "        input:checked + .slider:before {\n";
    html += "            transform: translateX(45px);\n";
    html += "        }\n";
    html += "        /* 小型开关样式 */\n";
    html += "        .small-toggle .toggle-switch {\n";
    html += "            width: 70px;\n";
    html += "            height: 35px;\n";
    html += "        }\n";
    html += "        .small-toggle .slider:before {\n";
    html += "            height: 27px;\n";
    html += "            width: 27px;\n";
    html += "        }\n";
    html += "        .small-toggle input:checked + .slider:before {\n";
    html += "            transform: translateX(35px);\n";
    html += "        }\n";
    html += "        .small-toggle .toggle-label {\n";
    html += "            font-size: 14px;\n";
    html += "        }\n";
    html += "        .control-group {\n";
    html += "            margin-bottom: 25px;\n";
    html += "        }\n";
    html += "        .control-label {\n";
    html += "            display: block;\n";
    html += "            font-size: 14px;\n";
    html += "            font-weight: 500;\n";
    html += "            color: #666;\n";
    html += "            margin-bottom: 10px;\n";
    html += "        }\n";
    html += "        .control-value {\n";
    html += "            font-weight: 600;\n";
    html += "            color: #333;\n";
    html += "        }\n";
    html += "        input[type=\"range\"] {\n";
    html += "            width: 100%;\n";
    html += "            height: 8px;\n";
    html += "            border-radius: 5px;\n";
    html += "            background: linear-gradient(to right, #87ceeb, #4682b4);\n";
    html += "            outline: none;\n";
    html += "            -webkit-appearance: none;\n";
    html += "            appearance: none;\n";
    html += "        }\n";
    html += "        input[type=\"range\"]::-webkit-slider-thumb {\n";
    html += "            -webkit-appearance: none;\n";
    html += "            appearance: none;\n";
    html += "            width: 20px;\n";
    html += "            height: 20px;\n";
    html += "            border-radius: 50%;\n";
    html += "            background: white;\n";
    html += "            cursor: pointer;\n";
    html += "            box-shadow: 0 2px 8px rgba(0, 0, 0, 0.2);\n";
    html += "            border: 2px solid #87ceeb;\n";
    html += "        }\n";
    html += "        input[type=\"range\"]::-moz-range-thumb {\n";
    html += "            width: 20px;\n";
    html += "            height: 20px;\n";
    html += "            border-radius: 50%;\n";
    html += "            background: white;\n";
    html += "            cursor: pointer;\n";
    html += "            box-shadow: 0 2px 8px rgba(0, 0, 0, 0.2);\n";
    html += "            border: 2px solid #87ceeb;\n";
    html += "        }\n";
    html += "        .runtime-container {\n";
    html += "            display: flex;\n";
    html += "            align-items: center;\n";
    html += "            justify-content: space-between;\n";
    html += "            margin-top: 10px;\n";
    html += "        }\n";
    html += "        .runtime-input {\n";
    html += "            width: 60px;\n";
    html += "            padding: 8px;\n";
    html += "            border: 2px solid #e2e8f0;\n";
    html += "            border-radius: 8px;\n";
    html += "            font-size: 16px;\n";
    html += "            text-align: center;\n";
    html += "            transition: border-color 0.3s ease;\n";
    html += "        }\n";
    html += "        .runtime-input:focus {\n";
    html += "            outline: none;\n";
    html += "            border-color: #667eea;\n";
    html += "        }\n";
    html += "        .runtime-unit {\n";
    html += "            font-size: 14px;\n";
    html += "            color: #666;\n";
    html += "            margin-left: 5px;\n";
    html += "        }\n";
    html += "        .confirm-btn {\n";
    html += "            padding: 8px 16px;\n";
    html += "            background: linear-gradient(135deg, #4169e1, #1e90ff);\n";
    html += "            color: white;\n";
    html += "            border: none;\n";
    html += "            border-radius: 8px;\n";
    html += "            font-size: 14px;\n";
    html += "            font-weight: 500;\n";
    html += "            cursor: pointer;\n";
    html += "            transition: opacity 0.3s ease;\n";
    html += "        }\n";
    html += "        .confirm-btn:hover {\n";
    html += "            opacity: 0.9;\n";
    html += "        }\n";
    html += "        .slider-container {\n";
    html += "            display: flex;\n";
    html += "            align-items: center;\n";
    html += "            gap: 10px;\n";
    html += "            margin-top: 10px;\n";
    html += "        }\n";
    html += "        .slider-btn {\n";
    html += "            width: 30px;\n";
    html += "            height: 30px;\n";
    html += "            border: 2px solid #1e90ff;\n";
    html += "            border-radius: 6px;\n";
    html += "            background: linear-gradient(135deg, #1e90ff, #4169e1);\n";
    html += "            color: white;\n";
    html += "            font-size: 18px;\n";
    html += "            font-weight: bold;\n";
    html += "            cursor: pointer;\n";
    html += "            transition: opacity 0.3s ease;\n";
    html += "            display: flex;\n";
    html += "            align-items: center;\n";
    html += "            justify-content: center;\n";
    html += "            user-select: none;\n";
    html += "        }\n";
    html += "        .slider-btn:hover {\n";
    html += "            opacity: 0.9;\n";
    html += "        }\n";
    html += "        .slider-btn:active {\n";
    html += "            transform: scale(0.95);\n";
    html += "        }\n";
    html += "        #brightness-slider, #speed-slider {\n";
    html += "            flex: 1;\n";
    html += "        }\n";
    html += "    </style>\n";
    html += "</head>\n";
    html += "<body>\n";
    html += "    <div class=\"app-container\">\n";
    html += "        <h1>风车灯控制</h1>\n";
    html += "        \n";

    html += "        <div class=\"toggle-container\">\n";
    html += "            <span class=\"toggle-label\">总开关</span>\n";
    html += "            <label class=\"toggle-switch\">\n";
    html += "                <input type=\"checkbox\" id=\"power-toggle\">\n";
    html += "                <span class=\"slider\"></span>\n";
    html += "            </label>\n";
    html += "        </div>\n";
    html += "        \n";
    html += "        <div class=\"toggle-row\">\n";
    html += "            <div class=\"toggle-container small-toggle\">\n";
    html += "                <span class=\"toggle-label\">风车开关</span>\n";
    html += "                <label class=\"toggle-switch\">\n";
    html += "                    <input type=\"checkbox\" id=\"windmill-toggle\">\n";
    html += "                    <span class=\"slider\"></span>\n";
    html += "                </label>\n";
    html += "            </div>\n";
    html += "            \n";
    html += "            <div class=\"toggle-container small-toggle\">\n";
    html += "                <span class=\"toggle-label\">灯开关</span>\n";
    html += "                <label class=\"toggle-switch\">\n";
    html += "                    <input type=\"checkbox\" id=\"light-toggle\">\n";
    html += "                    <span class=\"slider\"></span>\n";
    html += "                </label>\n";
    html += "            </div>\n";
    html += "        </div>\n";
    html += "        \n";
    html += "        <div class=\"control-group\">\n";
    html += "            <label class=\"control-label\">灯亮度: <span class=\"control-value\" id=\"brightness-value\">0</span></label>\n";
    html += "            <div class=\"slider-container\">\n";
    html += "                <button type=\"button\" class=\"slider-btn\" onclick=\"decreaseBrightness()\">-</button>\n";
    html += "                <input type=\"range\" id=\"brightness-slider\" min=\"0\" max=\"100\" value=\"0\" oninput=\"updateBrightness(this.value)\">\n";
    html += "                <button type=\"button\" class=\"slider-btn\" onclick=\"increaseBrightness()\">+</button>\n";
    html += "            </div>\n";
    html += "        </div>\n";
    html += "        \n";
    html += "        <div class=\"control-group\">\n";
    html += "            <label class=\"control-label\">风车转速: <span class=\"control-value\" id=\"speed-value\">0</span></label>\n";
    html += "            <div class=\"slider-container\">\n";
    html += "                <button type=\"button\" class=\"slider-btn\" onclick=\"decreaseSpeed()\">-</button>\n";
    html += "                <input type=\"range\" id=\"speed-slider\" min=\"0\" max=\"100\" value=\"0\" oninput=\"updateSpeed(this.value)\">\n";
    html += "                <button type=\"button\" class=\"slider-btn\" onclick=\"increaseSpeed()\">+</button>\n";
    html += "            </div>\n";
    html += "        </div>\n";
    html += "        \n";
    html += "        <div class=\"control-group\">\n";
    html += "            <label class=\"control-label\">风车方向: <span class=\"control-value\" id=\"direction-value\">顺时针</span></label>\n";
    html += "            <div class=\"toggle-container\">\n";
    html += "                <span class=\"toggle-label\">顺时针</span>\n";
    html += "                <label class=\"toggle-switch\">\n";
    html += "                    <input type=\"checkbox\" id=\"direction-toggle\" onchange=\"updateDirection(this.checked)\">\n";
    html += "                    <span class=\"slider\"></span>\n";
    html += "                </label>\n";
    html += "                <span class=\"toggle-label\">逆时针</span>\n";
    html += "            </div>\n";
    html += "        </div>\n";
    html += "        \n";
    html += "        <div class=\"control-group\">\n";
    html += "            <label class=\"control-label\">最大运行时间: <span class=\"control-value\" id=\"runtime-value\">60</span><span class=\"runtime-unit\">分钟</span></label>\n";
    html += "            <div class=\"runtime-container\">\n";
    html += "                <input type=\"number\" id=\"runtime-input\" min=\"1\" max=\"120\" value=\"60\" class=\"runtime-input\" onfocus=\"isTyping=true\" onblur=\"isTyping=false\">\n";
    html += "                <span class=\"runtime-unit\">分钟</span>\n";
    html += "                <button onclick=\"updateRunTime()\" class=\"confirm-btn\">确认</button>\n";
    html += "            </div>\n";
    html += "        </div>\n";
    html += "    </div>\n";
    html += "    \n";
    html += "    <script>\n";
    html += "        // 页面元素\n";
    html += "        var powerToggle = document.getElementById('power-toggle');\n";
    html += "        var windmillToggle = document.getElementById('windmill-toggle');\n";
    html += "        var lightToggle = document.getElementById('light-toggle');\n";
    html += "        var brightnessSlider = document.getElementById('brightness-slider');\n";
    html += "        var brightnessValue = document.getElementById('brightness-value');\n";
    html += "        var speedSlider = document.getElementById('speed-slider');\n";
    html += "        var speedValue = document.getElementById('speed-value');\n";
    html += "        var directionToggle = document.getElementById('direction-toggle');\n";
    html += "        var directionValue = document.getElementById('direction-value');\n";
    html += "        var runtimeInput = document.getElementById('runtime-input');\n";
    html += "        var runtimeValue = document.getElementById('runtime-value');\n";
    html += "        \n";
    html += "        // 标记用户是否正在输入\n";
    html += "        var isTyping = false;\n";
    html += "        \n";
    html += "        // WebSocket连接\n";
    html += "        var ws = new WebSocket('ws://' + window.location.hostname + ':81');\n";
    html += "        \n";
    html += "        // WebSocket连接打开时\n";
    html += "        ws.onopen = function() {\n";
    html += "            console.log('WebSocket连接已建立');\n";
    html += "        };\n";
    html += "        \n";
    html += "        // 接收WebSocket消息\n";
    html += "        ws.onmessage = function(event) {\n";
    html += "            console.log('收到WebSocket消息: ' + event.data);\n";
    html += "            try {\n";
    html += "                var state = JSON.parse(event.data);\n";
    html += "                // 更新UI\n";
    html += "                brightnessSlider.value = state.brightness;\n";
    html += "                brightnessValue.textContent = state.brightness;\n";
    html += "                speedSlider.value = state.speed;\n";
    html += "                speedValue.textContent = state.speed;\n";
    html += "                // 只有当用户不在输入时才更新输入框值\n";
    html += "                if (!isTyping) {\n";
    html += "                    runtimeInput.value = state.maxRunTime;\n";
    html += "                }\n";
    html += "                // 始终更新显示值\n";
    html += "                runtimeValue.textContent = state.maxRunTime;\n";
    html += "                // 更新风车方向\n";
    html += "                if (state.isClockwise !== undefined) {\n";
    html += "                    var isCounterClockwise = !state.isClockwise;\n";
    html += "                    directionToggle.checked = isCounterClockwise;\n";
    html += "                    directionValue.textContent = isCounterClockwise ? \"逆时针\" : \"顺时针\";\n";
    html += "                }\n";
    html += "                // 更新总开关状态\n";
    html += "                powerToggle.checked = state.isWindmillOn && state.isLightOn;\n";
    html += "                // 更新独立开关状态\n";
    html += "                windmillToggle.checked = state.isWindmillOn;\n";
    html += "                lightToggle.checked = state.isLightOn;\n";
    html += "            } catch (e) {\n";
    html += "                console.error('解析WebSocket消息失败: ' + e);\n";
    html += "            }\n";
    html += "        };\n";
    html += "        \n";
    html += "        // WebSocket连接关闭时\n";
    html += "        ws.onclose = function() {\n";
    html += "            console.log('WebSocket连接已关闭');\n";
    html += "        };\n";
    html += "        \n";
    html += "        // WebSocket发生错误时\n";
    html += "        ws.onerror = function(error) {\n";
    html += "            console.error('WebSocket错误: ' + error);\n";
    html += "        };\n";
    html += "        \n";
    html += "        // 发送控制命令\n";
    html += "        function sendControlRequest(action, value) {\n";
    html += "            var xhr = new XMLHttpRequest();\n";
    html += "            xhr.open('POST', '/control', true);\n";
    html += "            xhr.setRequestHeader('Content-Type', 'application/x-www-form-urlencoded');\n";
    html += "            xhr.onreadystatechange = function() {\n";
    html += "                if (xhr.readyState === 4 && xhr.status === 200) {\n";
    html += "                    // 请求成功，无需刷新页面，由WebSocket自动更新\n";
    html += "                }\n";
    html += "            };\n";
    html += "            var params = 'action=' + action;\n";
    html += "            if (value !== undefined) {\n";
    html += "                params += '&value=' + value;\n";
    html += "            }\n";
    html += "            xhr.send(params);\n";
    html += "        }\n";
    html += "        \n";
    html += "        // 总开关事件处理\n";
    html += "        powerToggle.addEventListener('change', function() {\n";
    html += "            if (this.checked) {\n";
    html += "                sendControlRequest('turnOn');\n";
    html += "            } else {\n";
    html += "                sendControlRequest('turnOff');\n";
    html += "            }\n";
    html += "        });\n";
    html += "        \n";
    html += "        // 风车开关事件处理\n";
    html += "        windmillToggle.addEventListener('change', function() {\n";
    html += "            if (this.checked) {\n";
    html += "                sendControlRequest('turnWindmillOn');\n";
    html += "            } else {\n";
    html += "                sendControlRequest('turnWindmillOff');\n";
    html += "            }\n";
    html += "        });\n";
    html += "        \n";
    html += "        // 灯开关事件处理\n";
    html += "        lightToggle.addEventListener('change', function() {\n";
    html += "            if (this.checked) {\n";
    html += "                sendControlRequest('turnLightOn');\n";
    html += "            } else {\n";
    html += "                sendControlRequest('turnLightOff');\n";
    html += "            }\n";
    html += "        });\n";
    html += "        \n";
    html += "        function updateBrightness(value) {\n";
    html += "            brightnessValue.textContent = value;\n";
    html += "            brightnessSlider.value = value;\n";
    html += "            sendControlRequest('setBrightness', value);\n";
    html += "        }\n";
    html += "        \n";
    html += "        function increaseBrightness() {\n";
    html += "            var currentValue = parseInt(brightnessSlider.value);\n";
    html += "            if (currentValue < 100) {\n";
    html += "                var newValue = currentValue + 1;\n";
    html += "                updateBrightness(newValue);\n";
    html += "            }\n";
    html += "        }\n";
    html += "        \n";
    html += "        function decreaseBrightness() {\n";
    html += "            var currentValue = parseInt(brightnessSlider.value);\n";
    html += "            if (currentValue > 0) {\n";
    html += "                var newValue = currentValue - 1;\n";
    html += "                updateBrightness(newValue);\n";
    html += "            }\n";
    html += "        }\n";
    html += "        \n";
    html += "        function updateSpeed(value) {\n";
    html += "            speedValue.textContent = value;\n";
    html += "            speedSlider.value = value;\n";
    html += "            sendControlRequest('setSpeed', value);\n";
    html += "        }\n";
    html += "        \n";
    html += "        function increaseSpeed() {\n";
    html += "            var currentValue = parseInt(speedSlider.value);\n";
    html += "            if (currentValue < 100) {\n";
    html += "                var newValue = currentValue + 1;\n";
    html += "                updateSpeed(newValue);\n";
    html += "            }\n";
    html += "        }\n";
    html += "        \n";
    html += "        function decreaseSpeed() {\n";
    html += "            var currentValue = parseInt(speedSlider.value);\n";
    html += "            if (currentValue > 0) {\n";
    html += "                var newValue = currentValue - 1;\n";
    html += "                updateSpeed(newValue);\n";
    html += "            }\n";
    html += "        }\n";
    html += "        \n";
    html += "        function updateRunTime() {\n";
    html += "            var value = runtimeInput.value;\n";
    html += "            runtimeValue.textContent = value;\n";
    html += "            sendControlRequest('setRunTime', value);\n";
    html += "        }\n";
    html += "        \n";
    html += "        function updateDirection(isCounterClockwise) {\n";
    html += "            var direction = isCounterClockwise ? 'counterClockwise' : 'clockwise';\n";
    html += "            directionValue.textContent = isCounterClockwise ? '逆时针' : '顺时针';\n";
    html += "            sendControlRequest('setDirection', direction);\n";
    html += "        }\n";
    html += "        \n";
    html += "        // 页面加载完成后，从URL参数获取初始状态（用于降级方案）\n";
    html += "        window.onload = function() {\n";
    html += "            var urlParams = new URLSearchParams(window.location.search);\n";
    html += "            var brightness = parseInt(urlParams.get('brightness') || '0');\n";
    html += "            var speed = parseInt(urlParams.get('speed') || '0');\n";
    html += "            var maxRunTime = parseInt(urlParams.get('maxRunTime') || '60');\n";
    html += "            var isWindmillOn = urlParams.get('isWindmillOn') === 'true';\n";
    html += "            var isLightOn = urlParams.get('isLightOn') === 'true';\n";
    html += "            \n";
    html += "            // 初始UI设置\n";
    html += "            brightnessSlider.value = brightness;\n";
    html += "            brightnessValue.textContent = brightness;\n";
    html += "            speedSlider.value = speed;\n";
    html += "            speedValue.textContent = speed;\n";
    html += "            runtimeInput.value = maxRunTime;\n";
    html += "            runtimeValue.textContent = maxRunTime;\n";
    html += "            currentStatus.textContent = '当前状态: 风车' + (isWindmillOn ? '开' : '关') + '，灯' + (isLightOn ? '开' : '关') + '，亮度: ' + brightness + '档位，转速: ' + speed + '档位，最大运行时间: ' + maxRunTime + '分钟';\n";
    html += "            powerToggle.checked = isWindmillOn && isLightOn;\n";
    html += "            // 初始化独立开关状态\n";
    html += "            windmillToggle.checked = isWindmillOn;\n";
    html += "            lightToggle.checked = isLightOn;\n";
    html += "        };\n";
    html += "    </script>\n";
    html += "</body>\n";
    html += "</html>\n";
    
    server_.send(200, "text/html", html);
}

/**
 * 处理控制请求
 */
void APControl::handleControl() {
    // 获取action参数
    String action = server_.arg("action");
    LOG_INFO("收到控制请求: %s", action.c_str());
    
    // 处理控制命令
    if (action == "toggleAll") {
        if (isAllOn_) {
            windmillLight_.turnAllOff();
        } else {
            windmillLight_.turnAllOn();
        }
    } else if (action == "turnOn") {
        windmillLight_.turnAllOn();
    } else if (action == "turnOff") {
        windmillLight_.turnAllOff();
    } else if (action == "turnWindmillOn") {
        LOG_INFO("打开风车");
        windmillLight_.turnWindmillOn();
    } else if (action == "turnWindmillOff") {
        LOG_INFO("关闭风车");
        windmillLight_.turnWindmillOff();
    } else if (action == "turnLightOn") {
        LOG_INFO("打开灯");
        windmillLight_.turnLightOn();
    } else if (action == "turnLightOff") {
        LOG_INFO("关闭灯");
        windmillLight_.turnLightOff();
    } else if (action == "setBrightness") {
        int brightness = server_.arg("value").toInt();
        LOG_INFO("设置灯亮度: %d", brightness);
        windmillLight_.setLightBrightness(brightness);
    } else if (action == "setSpeed") {
        int speed = server_.arg("value").toInt();
        LOG_INFO("设置风车转速: %d", speed);
        windmillLight_.setWindmillSpeed(speed);
    } else if (action == "setRunTime") {
        int runTime = server_.arg("value").toInt();
        LOG_INFO("设置最大运行时间: %d分钟", runTime);
        maxRunTime_ = runTime;
        // 设置windmillLight的最大运行时间
        windmillLight_.setMaxRunTime(runTime);
    } else if (action == "setDirection") {
        String direction = server_.arg("value");
        bool isClockwise = (direction == "clockwise");
        LOG_INFO("设置风车方向: %s", isClockwise ? "顺时针" : "逆时针");
        windmillLight_.setWindmillDirection(isClockwise);
    }
    
    // 更新状态
    updateState();
    
    // 更新状态到蓝牙
    bleControl.sendStatusUpdate();
    
    server_.send(200, "text/plain", "OK");
}

/**
 * 处理状态请求
 */
void APControl::handleState() {
    // 构建JSON响应
    String json = String("{") +
        String("\"isAllOn\":") + (isAllOn_ ? "true" : "false") + "," +
        String("\"isWindmillOn\":") + (isWindmillOn_ ? "true" : "false") + "," +
        String("\"isLightOn\":") + (isLightOn_ ? "true" : "false") + "," +
        String("\"windmillSpeed\":") + windmillSpeed_ + "," +
        String("\"lightBrightness\":") + lightBrightness_ + "," +
        String("\"maxRunTime\":") + maxRunTime_ +
        String("}");
    
    server_.send(200, "application/json", json);
}



/**
 * 处理404请求 - 重定向到控制页面，实现captive portal功能
 */
void APControl::handleNotFound() {
    // 重定向所有未找到的请求到控制页面
    server_.sendHeader("Location", "/");
    server_.send(302, "text/plain", "Redirecting to control page...");
}

/**
 * 初始化WebSocket服务器
 */
void APControl::initWebSocket() {
    // 设置WebSocket事件回调
    webSocket_.begin();
    webSocket_.onEvent(std::bind(&APControl::onWebSocketEvent, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4));
    LOG_INFO("WebSocket服务器已启动，端口: 81");
}

/**
 * WebSocket事件处理函数
 */
void APControl::onWebSocketEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length) {
    switch(type) {
        case WStype_DISCONNECTED: {
            LOG_INFO("WebSocket客户端 %u 已断开连接", num);
            break;
        }
        case WStype_CONNECTED: {
            IPAddress ip = webSocket_.remoteIP(num);
            LOG_INFO("WebSocket客户端 %u 已连接，IP: %d.%d.%d.%d", num, ip[0], ip[1], ip[2], ip[3]);
            // 发送当前状态给新连接的客户端
            sendStateToAllClients();
            break;
        }
        case WStype_TEXT: {
            // 处理客户端发送的文本消息
            String message = String((char*)payload).substring(0, length);
            LOG_INFO("收到WebSocket消息: %s", message.c_str());
            
            // 解析JSON消息
            if (message.startsWith("{")) {
                // 这里可以添加JSON解析逻辑，处理客户端直接通过WebSocket发送的控制命令
                // 目前我们仍然使用HTTP POST来处理控制命令
            }
            break;
        }
        default:
            break;
    }
}

/**
 * 发送当前状态给所有WebSocket客户端
 */
void APControl::sendStateToAllClients() {
    // 检查是否有客户端连接到AP
    if (WiFi.softAPgetStationNum() == 0) {
        return; // 没有客户端连接，不发送状态更新
    }
    
    // 构建JSON状态消息
    String json = String("{") +
        String("\"isWindmillOn\":") + (isWindmillOn_ ? "true" : "false") + "," +
        String("\"isLightOn\":") + (isLightOn_ ? "true" : "false") + "," +
        String("\"isAllOn\":") + (isAllOn_ ? "true" : "false") + "," +
        String("\"brightness\":") + lightBrightness_ + "," +
        String("\"speed\":") + windmillSpeed_ + "," +
        String("\"isClockwise\":") + (windmillClockwise_ ? "true" : "false") + "," +
        String("\"maxRunTime\":") + maxRunTime_ +
        String("}");
    
    // 发送给所有连接的客户端
    webSocket_.broadcastTXT(json);
    LOG_INFO("发送状态更新: %s", json.c_str());
}
