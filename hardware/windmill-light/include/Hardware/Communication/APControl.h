#ifndef AP_CONTROL_H
#define AP_CONTROL_H

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <WebSocketsServer.h>
#include "Hardware/Core/WindmillLight.h"

/**
 * AP模式控制类
 * 实现通过Wi-Fi AP模式控制风车灯
 */
class APControl {
public:
    /**
     * 构造函数
     * @param windmillLight 风车灯对象引用
     */
    explicit APControl(WindmillLight& windmillLight);
    
    /**
     * 析构函数
     */
    ~APControl();
    
    /**
     * 启动AP模式
     * @param ssid AP名称
     * @param password AP密码（可选）
     * @param timeoutMinutes 超时时间（分钟）
     */
    void start(const char* ssid, const char* password = nullptr, int timeoutMinutes = 2);
    
    /**
     * 停止AP模式
     */
    void stop();
    
    /**
     * 检查AP模式是否正在运行
     * @return true表示正在运行，false表示已停止
     */
    bool isRunning() const;
    
    /**
     * 处理Web服务器请求
     */
    void handleClient();
    
    /**
     * 更新设备状态（用于同步按键控制的状态到Web界面）
     */
    void updateState();
    
    /**
     * 发送状态更新给所有WebSocket客户端
     */
    void sendStateToAllClients();
    
private:
    WindmillLight& windmillLight_;  // 风车灯对象引用
    WebServer server_;       // Web服务器对象
    DNSServer dnsServer_;           // DNS服务器对象，用于自动跳转
    WebSocketsServer webSocket_;    // WebSocket服务器对象，用于双向通信
    unsigned long startTime_;       // AP启动时间
    int timeoutMinutes_;            // 超时时间（分钟）
    bool isRunning_;                // AP运行状态
    unsigned long lastStateUpdate_; // 上次状态更新时间
    
    // 设备状态
    bool isAllOn_;
    bool isWindmillOn_;
    bool isLightOn_;
    bool windmillClockwise_;
    int windmillSpeed_;
    int lightBrightness_;
    int maxRunTime_;
    
    // WebSocket相关方法
    void initWebSocket();
    void onWebSocketEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length);
    
    /**
     * 初始化Web服务器
     */
    void initWebServer();
    
    /**
     * 检查是否超时
     */
    void checkTimeout();
    
    // Web请求处理函数
    void handleRoot();
    void handleStatusPage();
    void handleControl();
    void handleState();
    void handleNotFound();
};

#endif // AP_CONTROL_H